/* s0_tests.inc - step S0 of T3 (plans/t3.md R11.5, R11.11): the loader's restore copy and the undo lines live in
   the context's tile work area (the perm arena), not on the stack. Both builds; T3's move joins t_s0_nest in
   the FULL build. gytest itself asserts after every test that no part is busy and none was asked for twice. */

static char S0W[GY__TILEMAX][GY__NAME_MAX + 1];
static char S0A[GY__LINE_MAX + 2], S0B[GY__LINE_MAX + 2], S0L[GY__LINE_MAX + 2];
static char S0T[GY__TMPL_MAX + 1];
static int s0_ntiles;
static void s0_frame(void) { int i; gy_begin(); for (i = 0; i < s0_ntiles; i++) if (gy_tile(S0W[i])) gy_text("w"); gy_end(); }
/* 64 names of 63 control bytes (4 bytes each escaped, G2's worst), all different in their first two bytes */
static void s0_names(void) {
    int i, k;
    for (i = 0; i < GY__TILEMAX; i++) {
        for (k = 0; k < GY__NAME_MAX; k++) S0W[i][k] = (char)(1 + (k * 7 + i) % 31);
        S0W[i][0] = (char)(1 + i / 31); S0W[i][1] = (char)(1 + i % 31); S0W[i][GY__NAME_MAX] = 0;
    }
}
/* T5's worst line (t5_line_worst's second part): 32 chained tree tiles, each a slot of a 31-byte name, 8 of
   them tagged with 31-byte regions; with overlays 32 floats with 64-share vectors; with FULL ;u= on all 64.
   The template goes into S0T, the line into S0L; returns the line's length */
static int s0_worst(void) {
    char esc[300];
    int at = 0, i, k, n, nt = 0;
    for (i = 0; i < 31; i++) at += sprintf(S0T + at, "H0.500(");
    for (i = 0; i < 32; i++) {
        if (i < 8) at += sprintf(S0T + at, "%s<region_%024d>{slot_%026d}%s", i ? "," : "", i, i, i ? ")" : "");
        else at += sprintf(S0T + at, ",{slot_%026d})", i);
    }
    at = sprintf(S0L, "gy2:v1:");
    for (i = 0; i < 31; i++) at += sprintf(S0L + at, "H0.500(");
    for (i = 0; i < 32; i++) {
        n = gy__tname_out(S0W[i], esc, sizeof esc, 0); esc[n] = 0;
        if (i < 8) at += sprintf(S0L + at, "%s<region_%024d>{slot_%026d:%s}%s", i ? "," : "", i, i, esc, i ? ")" : "");
        else at += sprintf(S0L + at, ",{slot_%026d:%s})", i, esc);
    }
    nt = 32;
#ifndef GUICY_NO_OVERLAY
    for (i = 32; i < 64; i++) {
        at += sprintf(S0L + at, ";F%d,%d,99999,99999@H0.016:0~", -99999 + i, -99999 + i);
        for (k = 0; k < 64; k++) at += sprintf(S0L + at, "%s%s", k ? "," : "", k < 63 ? "0.015" : "0.055");
        at += sprintf(S0L + at, "!63");
        n = gy__tname_out(S0W[i], esc, sizeof esc, 0); esc[n] = 0;
        at += sprintf(S0L + at, "[%s]", esc);
    }
    nt = 64;
#endif
#ifdef GUICY_TILING_FULL
    for (i = 0; i < nt; i++) {
        n = gy__tname_out(S0W[i], esc, sizeof esc, 0); esc[n] = 0;
        at += sprintf(S0L + at, "%s%x,16384.000,16384.000,%s", i ? "|" : ";u=", i < 32 ? GY_LOCK_USER : GY_LOCK_CLOSE | GY_LOCK_TABS, esc);
    }
#endif
    (void)k;
    s0_ntiles = nt;
    return at;
}
static int s0_open(void) {
    gy_shutdown();
    s0_names();
    s0_worst();
    if (!open_at(1540, 950)) return 0;
    gy_scale_set(1);
#ifdef GUICY_TILING_FULL
    gy_allow_user_lock(1);
#endif
    if (!gy_tiles_template(S0T)) { LOG("the chain template: %s; ", gy_last_error()); return 0; }
    frames(s0_frame, 2);
    return 1;
}
static int s0_free(void) { return gy__c.twork_busy == 0 && gy__test_twork_nest == 0; }

/* the deepest line the loader takes: 63 chained containers over 64 leaves (G2's depth 64) */
static int s0_chain(char *l) {
    char esc[300];
    int at = sprintf(l, "gy2:v1:"), i, n;
    for (i = 0; i < 63; i++) at += sprintf(l + at, "H0.500(");
    for (i = 0; i < 64; i++) { n = gy__tname_out(S0W[i], esc, sizeof esc, 0); esc[n] = 0; at += sprintf(l + at, "%s[%s]%s", i ? "," : "", esc, i ? ")" : ""); }
    return at;
}
/* the thread with a 64 KB stack: load, (FULL) a user step and its undo, save; with arg: the 64-deep chain */
static volatile LONG s0_thread_ok;
static DWORD WINAPI s0_thread(LPVOID arg) {
    int ok = 1;
    if (arg) { ok = gy_tiles_load(S0L) && gy_tiles_save(S0B, sizeof S0B); InterlockedExchange(&s0_thread_ok, ok ? 1 : 2); return 0; }
    ok = ok && gy_tiles_load(S0L);
#ifdef GUICY_TILING_FULL
    ok = ok && gy_tile_user_lock(S0W[0], 0);   /* a user step: gy__ubegin and gy__uend (the UEND part) */
    ok = ok && gy_layout_undo_count() == 1;
    ok = ok && gy_layout_undo();               /* the UUNDO part, then the loader's LOAD part */
#endif
    ok = ok && gy_tiles_save(S0B, sizeof S0B);
    InterlockedExchange(&s0_thread_ok, ok ? 1 : 2);
    return 0;
}

/* --- t_s0_stack: the work area exists, stays one block, and a 64 KB stack loads, undoes and saves --------- */
static int t_s0_stack(void) {
    unsigned char *w0;
    int i, len;
    HANDLE th;
    if (!s0_open()) return 0;
    CHECK(gy__c.twork == NULL, "the work area exists before any load");
    len = (int)strlen(S0L);
    CHECK(gy_tiles_load(S0L), "T5's worst line (%d bytes) did not load: %s", len, gy_last_error());
    frames(s0_frame, 2);
    w0 = gy__c.twork;
    CHECK(w0 != NULL && s0_free(), "after a load: work area %p, busy %x, nested %d", (void *)w0, gy__c.twork_busy, gy__test_twork_nest);
    CHECK(gy_tiles_save(S0A, sizeof S0A), "the save: %s", gy_last_error());
    for (i = 0; i < 100; i++) {
        CHECK(gy_tiles_load(S0A), "load %d: %s", i, gy_last_error());
        CHECK(gy__c.twork == w0 && s0_free(), "load %d: the work area moved (%p, was %p) or is busy (%x, nested %d)", i, (void *)gy__c.twork, (void *)w0, gy__c.twork_busy, gy__test_twork_nest);
    }
    frames(s0_frame, 2);
    CHECK(gy_tiles_save(S0B, sizeof S0B) && !strcmp(S0A, S0B), "save, 100 loads, save differ");
    /* the same on a thread with a 64 KB stack (a reservation: the stack can't grow past it) */
    s0_thread_ok = 0;
    th = CreateThread(NULL, 64 * 1024, s0_thread, NULL, STACK_SIZE_PARAM_IS_A_RESERVATION, NULL);
    CHECK(th != NULL, "CreateThread failed (%lu)", GetLastError());
    WaitForSingleObject(th, 60000);
    CloseHandle(th);
    CHECK(s0_thread_ok == 1, "the 64 KB thread: %s (%s)", s0_thread_ok == 2 ? "a step failed" : "did not end", gy_last_error());
    CHECK(gy__c.twork == w0 && s0_free(), "after the thread: busy %x, nested %d", gy__c.twork_busy, gy__test_twork_nest);
    CHECK(!strcmp(S0A, S0B), "the thread's save differs from the line before it");
    /* the deepest tree (no template: a chain of plain leaves) on the same 64 KB stack */
    gy_shutdown();
    if (!open_at(1540, 950)) return 0;
    s0_ntiles = 64;
    frames(s0_frame, 2);
    s0_chain(S0L);
    s0_thread_ok = 0;
    th = CreateThread(NULL, 64 * 1024, s0_thread, (LPVOID)1, STACK_SIZE_PARAM_IS_A_RESERVATION, NULL);
    CHECK(th != NULL, "CreateThread failed (%lu)", GetLastError());
    WaitForSingleObject(th, 60000);
    CloseHandle(th);
    CHECK(s0_thread_ok == 1 && !strcmp(S0L, S0B), "the 64 KB thread, a 64-deep line: %s (%s)", s0_thread_ok == 2 ? "refused or saved differently" : "did not end", gy_last_error());
    /* no memory for the work area: a load refuses and changes nothing; the next load works */
    gy_shutdown();
    if (!s0_open()) return 0;
    CHECK(gy_tiles_load(S0L), "the reload: %s", gy_last_error());
    frames(s0_frame, 2);
    gy_tiles_save(S0A, sizeof S0A);
    gy_shutdown();
    if (!s0_open()) return 0;
    gy_tiles_save(S0B, sizeof S0B);
    gy__test_twork_fail = 1;
    CHECK(!gy_tiles_load(S0A) && strstr(gy_last_error(), "out of memory") && gy__c.twork == NULL, "no memory: the load went on (%s)", gy_last_error());
    gy_tiles_save(S0L, sizeof S0L);
    CHECK(!strcmp(S0B, S0L), "no memory: the refused load changed the layout");
    CHECK(gy_tiles_load(S0A) && gy__c.twork != NULL && s0_free(), "the next load: %s", gy_last_error());
    LOG("T5's worst line %d bytes; one work area of %d bytes over 100 loads; a 64 KB stack thread loaded%s and saved; no memory: refused, unchanged; ",
        len, (int)GY__TW_TOTAL,
#ifdef GUICY_TILING_FULL
        ", undid a user step"
#else
        ""
#endif
        );
    return 1;
}

/* --- t_s0_nest: every part free between uses in one frame; a forced re-entry fails loudly ------------------ */
static int s0_reenter(int part, const char *what) {   /* hold the part, then use it again through the public call */
    void *p;
    int r = 1, same = 1;
#ifdef GUICY_TILING_FULL
    if (part != GY__TW_LOAD && !gy_tile_user_lock(S0W[3], !gy__c.tl[gy__tile_find(gy__hash(S0W[3], 0x711E))].ulock)) { LOG("%s: no step to undo; ", what); return 0; }
#endif
    if (!(p = gy__twork(part))) { LOG("%s: the part could not be taken (%s); ", what, gy_last_error()); return 0; }
    gy_tiles_save(S0A, sizeof S0A);
    if (part == GY__TW_LOAD) r = gy_tiles_load(S0A);
#ifdef GUICY_TILING_FULL
    else if (part == GY__TW_UUNDO) r = gy_layout_undo();   /* refused: the ring and the layout untouched */
    else if (part == GY__TW_UEND) { (void)gy_tile_user_lock(S0W[4], 0); r = gy_layout_undo_count() != 0; same = 0; }   /* the step applies, the ring clears */
    else if (part == GY__TW_SNAP) r = gy_tile_send(S0W[22], 3);   /* T3: refused, nothing moved */
#endif
    gy__twork_done(part);
    gy_tiles_save(S0B, sizeof S0B);
    if (r || gy__test_twork_nest != 1 || !strstr(gy_last_error(), "nested") || (same && strcmp(S0A, S0B)) || gy__tn_check()) {
        LOG("%s: a nested use returned %d, counted %d, error \"%s\", line %s; ", what, r, gy__test_twork_nest, gy_last_error(), strcmp(S0A, S0B) ? "changed" : "kept");
        return 0;
    }
    gy__test_twork_nest = 0;                   /* the loud failure was the point */
    return 1;
}
static int t_s0_nest(void) {
    int i, n = 0;
    if (!s0_open()) return 0;
    CHECK(gy_tiles_load(S0L), "the line: %s", gy_last_error());
    frames(s0_frame, 2);
#ifdef GUICY_TILING_FULL
    CHECK(gy_tile_user_lock(S0W[20], 0), "S0W[20]'s user lock (a lift needs it off)");
#endif
#ifndef GUICY_NO_OVERLAY
    CHECK(gy_tile_place(S0W[40], GY_PLACE_TREE), "a float lowered, so a slot is free for the lift: %s", gy_last_error());   /* the line fills all 32 */
    frames(s0_frame, 2);
#endif
    gy_tiles_save(S0A, sizeof S0A);
    /* one frame: a load, an undo, (T3) a move, (T4) a lift, each with every part free after it */
    gy_begin();
    for (i = 0; i < s0_ntiles; i++) if (gy_tile(S0W[i])) gy_text("w");
    CHECK(gy_tiles_load(S0A) && s0_free(), "in the frame: the load (%s), busy %x", gy_last_error(), gy__c.twork_busy); n++;
#ifdef GUICY_TILING_FULL
    CHECK(gy_tile_user_lock(S0W[2], 0) && s0_free(), "in the frame: a user step, busy %x", gy__c.twork_busy);
    CHECK(gy_layout_undo() && s0_free(), "in the frame: the undo (%s), busy %x", gy__c.lock_msg, gy__c.twork_busy); n++;
#endif
#ifdef GUICY_TILING_FULL
    gy_workspaces(3);                          /* T3: a move takes the SNAP part */
    CHECK(gy_tile_send(S0W[21], 2) && gy_tile_workspace(S0W[21]) == 2 && s0_free(), "in the frame: the T3 move (%s), busy %x", gy_last_error(), gy__c.twork_busy); n++;
#endif
#ifndef GUICY_NO_OVERLAY
    CHECK(gy_tile_place(S0W[20], GY_PLACE_FLOAT) && s0_free(), "in the frame: the lift (%s), busy %x", gy__c.lock_msg, gy__c.twork_busy); n++;
#endif
    gy_end();
    frames(s0_frame, 2);
    CHECK(s0_free() && gy__tn_check() == 0, "after the frame: busy %x, check %d", gy__c.twork_busy, gy__tn_check());
    /* forced re-entry: the part held, the public call uses it again */
    if (!s0_reenter(GY__TW_LOAD, "load")) return 0;
#ifdef GUICY_TILING_FULL
    if (!s0_reenter(GY__TW_UUNDO, "undo")) return 0;
    if (!s0_reenter(GY__TW_UEND, "undo step")) return 0;
    if (!s0_reenter(GY__TW_SNAP, "workspace move")) return 0;
#endif
    CHECK(s0_free(), "after the re-entries: busy %x", gy__c.twork_busy);
    LOG("%d uses in one frame, every part free between them; re-entry refused loudly (NULL, gy_last_error, the test counter), the line unchanged; ", n);
    return 1;
}
