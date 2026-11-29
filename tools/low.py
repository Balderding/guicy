"""Run a command hidden and below normal priority, so builds and tests never slow the user's PC or show a window.

    python -I tools/low.py build.cmd                 the build (cmd and every clang it starts inherit the class)
    python -I tools/low.py build\\gytest.exe --shots a test run

Output and the exit code are passed through. Children inherit BELOW_NORMAL_PRIORITY_CLASS; CREATE_NO_WINDOW means
no console ever appears. (A test tool only: the library itself never changes its priority.)
"""
import subprocess, sys, os

BELOW_NORMAL = 0x00004000
NO_WINDOW = 0x08000000


def main():
    if len(sys.argv) < 2:
        print(__doc__)
        return 2
    root = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
    cmd = sys.argv[1:]
    if cmd[0].lower().endswith(('.cmd', '.bat')):
        cmd = ['cmd.exe', '/d', '/c'] + [os.path.join(root, cmd[0]) if not os.path.isabs(cmd[0]) else cmd[0]] + cmd[1:]
    elif not os.path.isabs(cmd[0]):
        cmd[0] = os.path.join(root, cmd[0])
    p = subprocess.run(cmd, cwd=root, creationflags=BELOW_NORMAL | NO_WINDOW, stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
    sys.stdout.write(p.stdout.decode('utf-8', 'replace'))
    return p.returncode


if __name__ == '__main__':
    sys.exit(main())
