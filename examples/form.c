/* form.c - a settings form: text fields, a number, a slider, a choice, check boxes and an OK button.
   Build: clang -O2 form.c -lgdi32 -luser32 (or gcc)
   Run:   form.exe   (or form.exe --render out.bmp: see example_shot.h)
   Tab and Shift+Tab walk the fields; Enter in a field presses the accent button. */
#define GUICY_IMPLEMENTATION
#include "guicy.h"
#include "example_shot.h"

static char name[64] = "Ada Lovelace", mail[64] = "ada@example.org";
static int age = 36, plan = 1, news = 1, terms, saved;
static float volume = 0.6f;

static void ui(void) {
    static const float two[2] = { 140, 0 };        /* a 140-DIP label column, the rest for the field */
    static const char *const plans[3] = { "Free", "Team", "Business" };
    gy_section("Account");
    gy_row(2, two);
    gy_text("Name");     gy_field("##name", name, sizeof name, 0, "Your name");
    gy_text("E-mail");   gy_field("##mail", mail, sizeof mail, 0, "name@example.org");
    gy_text("Age");      gy_number_i("##age", &age, 0, 130);
    gy_text("Volume");   gy_slider("##vol", &volume, 0, 1);
    gy_text("Language"); { static int lang; gy_combo("##lang", &lang, "English\0Deutsch\0Fran\xC3\xA7" "ais\0"); }
    gy_row(0, NULL);
    gy_section("Plan");
    gy_row(3, NULL);
    gy_radios(plans, 3, &plan);
    gy_row(0, NULL);
    gy_check("Send me the newsletter", &news);
    gy_check("I agree to the terms", &terms);
    if (gy_button_accent("Save")) saved++;      /* Enter in any field presses this too */
    if (saved) gy_text("Saved %d time%s.", saved, saved == 1 ? "" : "s");
}

int main(int argc, char **argv) {
    int r = ex_render(argc, argv, 520, 480, ui);
    if (r >= 0) return r;
    if (!gy_open(&(gy_desc){ .title = "GUICy form", .w = 520, .h = 480 })) return 1;
    while (gy_frame()) ui();
    gy_shutdown();
    return 0;
}
