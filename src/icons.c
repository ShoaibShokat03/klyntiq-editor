/* Icons, drawn from lines and shapes so they stay sharp at every size.
   A picture is 24 x 24. M x y: go to, L x y: line to, C x y r: circle, D x y r: dot, R x y w h r: filled box with round corners, W n: line width, F: fill the outlines that follow, S: back to lines. */

enum { G_STOP = 0xF001, G_OUT, G_BIN, G_SAVE, G_CUT, G_COPY, G_PASTE, G_UNDO, G_REDO, G_LINES, G_NOTE, G_DESKTOP, G_TABLET, G_PHONE, G_TURN, G_SIDE, G_PROJECT, G_SEND, G_IDEA, G_CHAT, G_BRANCH };
static const struct { int code; const char *path; } icons[] = {
    { 0xE8A5, "M 8 3 L 15 3 L 20 8 L 20 17 L 8 17 L 8 3 M 15 3 L 15 8 L 20 8 M 8 7 L 4 7 L 4 21 L 16 21 L 16 17" },
    { 0xE721, "C 10 10 6.5 M 14.7 14.7 L 21 21" },
    { 0xE768, "M 7 4 L 19 12 L 7 20 L 7 4" },
    { 0xE756, "M 3 4 L 21 4 L 21 20 L 3 20 L 3 4 M 6.5 8.5 L 10 12 L 6.5 15.5 M 12 16 L 17 16" },
    { 0xE713, "M 19 10.1 L 21.7 10.4 L 21.7 13.6 L 19 13.9 L 18.2 15.6 L 20 17.7 L 17.7 20 L 15.6 18.2 L 13.9 19 L 13.6 21.7 L 10.4 21.7 L 10.1 19 L 8.4 18.2 L 6.3 20 L 4 17.7 L 5.8 15.6 L 5 13.9 L 2.3 13.6 L 2.3 10.4 L 5 10.1 L 5.8 8.4 L 4 6.3 L 6.3 4 L 8.4 5.8 L 10.1 5 L 10.4 2.3 L 13.6 2.3 L 13.9 5 L 15.6 5.8 L 17.7 4 L 20 6.3 L 18.2 8.4 L 19 10.1 C 12 12 3.2" },
    { 0xE774, "C 12 12 9 M 3 12 L 21 12 M 16.2 12 L 16.1 14 L 15.8 15.9 L 15.3 17.6 L 14.6 19 L 13.8 20.1 L 12.9 20.8 L 12 21 L 11.1 20.8 L 10.2 20.1 L 9.4 19 L 8.7 17.6 L 8.2 15.9 L 7.9 14 L 7.8 12 L 7.9 10 L 8.2 8.1 L 8.7 6.4 L 9.4 5 L 10.2 3.9 L 11.1 3.2 L 12 3 L 12.9 3.2 L 13.8 3.9 L 14.6 5 L 15.3 6.4 L 15.8 8.1 L 16.1 10 L 16.2 12" },
    { 0xE712, "D 5 12 1.7 D 12 12 1.7 D 19 12 1.7" },
    { 0xE7C3, "M 12 21 L 5 21 L 5 3 L 13 3 L 19 9 L 19 12 M 13 3 L 13 9 L 19 9 M 18 15 L 18 22 M 14.5 18.5 L 21.5 18.5" },
    { 0xE8E5, "M 12 21 L 5 21 L 5 3 L 13 3 L 19 9 L 19 12 M 13 3 L 13 9 L 19 9 M 14.5 21.5 L 21 15 M 16.5 15 L 21 15 L 21 19.5" },
    { 0xE8F4, "M 12 19 L 3 19 L 3 5 L 9 5 L 11 7.5 L 21 7.5 L 21 12 M 18 14.5 L 18 21.5 M 14.5 18 L 21.5 18" },
    { 0xE8B7, "M 3 19 L 3 5 L 9 5 L 11 7.5 L 19 7.5 L 19 10.5 M 3 19 L 6.5 10.5 L 22 10.5 L 18.5 19 L 3 19" },
    { 0xE72C, "M 19.7 14.1 L 19.2 15.4 L 18.5 16.7 L 17.6 17.8 L 16.4 18.7 L 15.2 19.3 L 13.8 19.8 L 12.4 20 L 10.9 19.9 L 9.5 19.6 L 8.2 19 L 7 18.2 L 6 17.2 L 5.1 16.1 L 4.5 14.8 L 4.1 13.4 L 4 12 L 4.1 10.5 L 4.5 9.1 L 5.2 7.8 L 6 6.7 L 7.1 5.7 L 8.3 4.9 L 9.6 4.4 L 11 4.1 L 12.5 4 L 13.9 4.2 L 15.3 4.7 L 16.5 5.4 L 17.6 6.3 L 18.6 7.4 M 18.9 3 L 18.9 7.6 L 14.3 7.6" },
    { 0xE8C4, "M 8 3 L 21 3 L 21 16 M 3 8 L 16 8 L 16 21 L 3 21 L 3 8 M 6.5 14.5 L 12.5 14.5" },
    { 0xE8BB, "M 6 6 L 18 18 M 18 6 L 6 18" },
    { 0xE70D, "M 5.5 9 L 12 15.5 L 18.5 9" },
    { 0xE76C, "M 9 5.5 L 15.5 12 L 9 18.5" },
    { 0xE74A, "M 12 20 L 12 4.5 M 5.5 11 L 12 4.5 L 18.5 11" },
    { 0xE74B, "M 12 4 L 12 19.5 M 5.5 13 L 12 19.5 L 18.5 13" },
    { 0xE710, "M 12 4.5 L 12 19.5 M 4.5 12 L 19.5 12" },
    { 0xE738, "M 4.5 12 L 19.5 12" },
    { 0xE8AB, "M 4 8 L 19 8 M 15 4 L 19 8 L 15 12 M 20 16 L 5 16 M 9 12 L 5 16 L 9 20" },
    { 0xE70F, "M 4 20 L 5 15.5 L 16 4.5 L 19.5 8 L 8.5 19 L 4 20 M 13.5 7 L 17 10.5" },
    { 0xE790, "M 3 4 L 21 4 L 21 20 L 3 20 L 3 4 M 3 8.5 L 21 8.5 M 9 8.5 L 9 20" },
    { 0xE765, "M 2.5 6 L 21.5 6 L 21.5 18 L 2.5 18 L 2.5 6 M 8 14.8 L 16 14.8 D 6.5 10 1.1 D 10.2 10 1.1 D 13.8 10 1.1 D 17.5 10 1.1" },
    { 0xE946, "C 12 12 9 M 12 11 L 12 17 D 12 7.6 1.2" },
    { G_STOP, "R 5 5 14 14 2" },
    { G_OUT, "M 13 4 L 20 4 L 20 11 M 20 4 L 11 13 M 17 13 L 17 20 L 4 20 L 4 7 L 11 7" },
    { G_BIN, "M 4 6.5 L 20 6.5 M 9 6.5 L 9 3.5 L 15 3.5 L 15 6.5 M 6 6.5 L 7 20.5 L 17 20.5 L 18 6.5 M 10 10.5 L 10 17 M 14 10.5 L 14 17" },
    { G_SAVE, "M 4 4 L 16.5 4 L 20 7.5 L 20 20 L 4 20 L 4 4 M 8 4 L 8 9 L 15 9 L 15 4 M 7.5 20 L 7.5 13.5 L 16.5 13.5 L 16.5 20" },
    { G_CUT, "C 6.5 18 2.8 C 17.5 18 2.8 M 8.2 15.6 L 17 3.5 M 15.8 15.6 L 7 3.5" },
    { G_COPY, "M 8.5 8.5 L 20 8.5 L 20 20.5 L 8.5 20.5 L 8.5 8.5 M 5.5 15.5 L 4 15.5 L 4 3.5 L 15.5 3.5 L 15.5 5.5" },
    { G_PASTE, "M 8 4.5 L 5 4.5 L 5 21 L 19 21 L 19 4.5 L 16 4.5 M 8.5 3 L 15.5 3 L 15.5 6.5 L 8.5 6.5 L 8.5 3 M 8.5 11.5 L 15.5 11.5 M 8.5 15.5 L 15.5 15.5" },
    { G_UNDO, "M 8 4.5 L 3.5 9 L 8 13.5 M 3.5 9 L 15 9 L 18.5 10.8 L 20 14 L 18.5 17.2 L 15 19 L 10 19" },
    { G_REDO, "M 16 4.5 L 20.5 9 L 16 13.5 M 20.5 9 L 9 9 L 5.5 10.8 L 4 14 L 5.5 17.2 L 9 19 L 14 19" },
    { G_LINES, "M 4 5.5 L 20 5.5 M 8 10 L 20 10 M 8 14.5 L 20 14.5 M 4 19 L 20 19" },
    { G_BRANCH, "C 7 5 2.6 C 7 19 2.6 C 17.5 8 2.6 M 7 7.6 L 7 16.4 M 17.5 10.6 L 17 12.5 L 14 14 L 7 15" },
    { G_NOTE, "M 10 4 L 5 20 M 19 4 L 14 20" },
    { G_DESKTOP, "M 3 4 L 21 4 L 21 16 L 3 16 L 3 4 M 12 16 L 12 20 M 8 20 L 16 20" },
    { G_TABLET, "M 5 3 L 19 3 L 19 21 L 5 21 L 5 3 D 12 18 1.2" },
    { G_PHONE, "M 7 2.5 L 17 2.5 L 17 21.5 L 7 21.5 L 7 2.5 M 10.5 18.5 L 13.5 18.5" },
    { G_TURN, "M 3 10 L 14 10 L 14 21 L 3 21 L 3 10 M 11 4 L 17 4 L 20 7 L 20 14 M 17 11.5 L 20 14.5 L 23 11.5" },
    { G_SEND, "M 3 4 L 21 12 L 3 20 L 6 12 L 3 4 M 6 12 L 13 12" },
    { G_CHAT, "M 4 5 L 20 5 L 20 16 L 11.5 16 L 7.5 20 L 7.5 16 L 4 16 L 4 5 M 8 9 L 16 9 M 8 12.3 L 13 12.3" },
    { G_IDEA, "M 9 17 L 9 15 L 7.2 13.2 L 6.2 11.2 L 6 9 L 6.8 6.4 L 8.6 4.4 L 11 3.2 L 13 3.2 L 15.4 4.4 L 17.2 6.4 L 18 9 L 17.8 11.2 L 16.8 13.2 L 15 15 L 15 17 L 9 17 M 9.5 20.5 L 14.5 20.5" },
    { G_PROJECT, "M 4 4 L 10 4 L 10 10 L 4 10 L 4 4 M 14 4 L 20 4 L 20 10 L 14 10 L 14 4 M 4 14 L 10 14 L 10 20 L 4 20 L 4 14 M 17 13.5 L 17 20.5 M 13.5 17 L 20.5 17" },
    { G_SIDE, "M 3 4 L 21 4 L 21 20 L 3 20 L 3 4 M 12 4 L 12 20 M 15 9.5 L 17.5 12 L 15 14.5" },
    { 0, 0 } };

static const char P_SHIELD[] = "F M 2.5 1.5 L 21.5 1.5 L 19.6 19.2 L 12 22.5 L 4.4 19.2 L 2.5 1.5",
    P_TILE[] = "R 1.5 1.5 21 21 3.5",
    P_OVAL[] = "F M 23.8 12 L 23.6 13.3 L 23.1 14.6 L 22.2 15.8 L 21 16.9 L 19.6 17.8 L 17.9 18.6 L 16 19.1 L 14 19.5 L 12 19.6 L 10 19.5 L 8 19.1 L 6.1 18.6 L 4.4 17.8 L 3 16.9 L 1.8 15.8 L 0.9 14.6 L 0.4 13.3 L 0.2 12 L 0.4 10.7 L 0.9 9.4 L 1.8 8.2 L 3 7.1 L 4.4 6.2 L 6.1 5.4 L 8 4.9 L 10 4.5 L 12 4.4 L 14 4.5 L 16 4.9 L 17.9 5.4 L 19.6 6.2 L 21 7.1 L 22.2 8.2 L 23.1 9.4 L 23.6 10.7 L 23.8 12",
    P_BRACES[] = "W 2.2 M 9.5 3 L 7.5 3.4 L 6.6 5 L 6.6 9.2 L 5.6 11.2 L 3.6 12 L 5.6 12.8 L 6.6 14.8 L 6.6 19 L 7.5 20.6 L 9.5 21 M 14.5 3 L 16.5 3.4 L 17.4 5 L 17.4 9.2 L 18.4 11.2 L 20.4 12 L 18.4 12.8 L 17.4 14.8 L 17.4 19 L 16.5 20.6 L 14.5 21",
    P_ATOM[] = "W 1.5 M 22.8 12 L 22.6 12.9 L 21.9 13.7 L 20.7 14.5 L 19.2 15.2 L 17.4 15.7 L 15.3 16.1 L 13.1 16.3 L 10.9 16.3 L 8.7 16.1 L 6.6 15.7 L 4.8 15.2 L 3.3 14.5 L 2.1 13.7 L 1.4 12.9 L 1.2 12 L 1.4 11.1 L 2.1 10.3 L 3.3 9.5 L 4.8 8.8 L 6.6 8.3 L 8.7 7.9 L 10.9 7.7 L 13.1 7.7 L 15.3 7.9 L 17.4 8.3 L 19.2 8.8 L 20.7 9.5 L 21.9 10.3 L 22.6 11.1 L 22.8 12 M 17.4 21.4 L 16.5 21.6 L 15.4 21.4 L 14.2 20.8 L 12.8 19.9 L 11.5 18.5 L 10.1 16.9 L 8.9 15.1 L 7.7 13.2 L 6.8 11.2 L 6.1 9.2 L 5.6 7.3 L 5.4 5.7 L 5.6 4.3 L 5.9 3.3 L 6.6 2.6 L 7.5 2.4 L 8.6 2.6 L 9.8 3.2 L 11.2 4.1 L 12.5 5.5 L 13.9 7.1 L 15.1 8.9 L 16.3 10.8 L 17.2 12.8 L 17.9 14.8 L 18.4 16.7 L 18.6 18.3 L 18.4 19.7 L 18.1 20.7 L 17.4 21.4 M 6.6 21.4 L 5.9 20.7 L 5.6 19.7 L 5.4 18.3 L 5.6 16.7 L 6.1 14.8 L 6.8 12.8 L 7.7 10.8 L 8.9 8.9 L 10.1 7.1 L 11.5 5.5 L 12.8 4.1 L 14.2 3.2 L 15.4 2.6 L 16.5 2.4 L 17.4 2.6 L 18.1 3.3 L 18.4 4.3 L 18.6 5.7 L 18.4 7.3 L 17.9 9.2 L 17.2 11.2 L 16.3 13.2 L 15.1 15.1 L 13.9 16.9 L 12.5 18.5 L 11.2 19.9 L 9.8 20.8 L 8.6 21.4 L 7.5 21.6 L 6.6 21.4 D 12 12 2",
    P_CODE[] = "W 2.2 M 7.5 6 L 1.8 12 L 7.5 18 M 16.5 6 L 22.2 12 L 16.5 18 M 14 4 L 10 20",
    P_PICTURE[] = "W 1.8 M 2.5 4 L 21.5 4 L 21.5 20 L 2.5 20 L 2.5 4 D 8 9 2 F M 4 18.6 L 10 12.5 L 13 15.4 L 16.5 11 L 20.2 15.5 L 20.2 18.6 L 4 18.6",
    P_COG[] = "F M 19 10.1 L 21.7 10.4 L 21.7 13.6 L 19 13.9 L 18.2 15.6 L 20 17.7 L 17.7 20 L 15.6 18.2 L 13.9 19 L 13.6 21.7 L 10.4 21.7 L 10.1 19 L 8.4 18.2 L 6.3 20 L 4 17.7 L 5.8 15.6 L 5 13.9 L 2.3 13.6 L 2.3 10.4 L 5 10.1 L 5.8 8.4 L 4 6.3 L 6.3 4 L 8.4 5.8 L 10.1 5 L 10.4 2.3 L 13.6 2.3 L 13.9 5 L 15.6 5.8 L 17.7 4 L 20 6.3 L 18.2 8.4 L 19 10.1 M 15.3 12 L 15.1 13 L 14.7 13.9 L 13.9 14.7 L 13 15.1 L 12 15.3 L 11 15.1 L 10.1 14.7 L 9.3 13.9 L 8.9 13 L 8.7 12 L 8.9 11 L 9.3 10.1 L 10.1 9.3 L 11 8.9 L 12 8.7 L 13 8.9 L 13.9 9.3 L 14.7 10.1 L 15.1 11 L 15.3 12",
    P_DATA[] = "F M 3.5 5.2 L 3.7 4.6 L 4.1 4 L 4.9 3.4 L 6 2.9 L 7.3 2.5 L 8.7 2.2 L 10.3 2.1 L 12 2 L 13.7 2.1 L 15.3 2.2 L 16.7 2.5 L 18 2.9 L 19.1 3.4 L 19.9 4 L 20.3 4.6 L 20.5 5.2 L 20.5 18.8 L 20.3 19.4 L 19.9 20 L 19.1 20.6 L 18 21.1 L 16.7 21.5 L 15.3 21.8 L 13.7 21.9 L 12 22 L 10.3 21.9 L 8.7 21.8 L 7.3 21.5 L 6 21.1 L 4.9 20.6 L 4.1 20 L 3.7 19.4 L 3.5 18.8 L 3.5 5.2",
    P_DATA2[] = "W 1.6 M 20.5 5.8 L 20.3 6.5 L 19.7 7.1 L 18.6 7.7 L 17.3 8.1 L 15.7 8.5 L 13.9 8.7 L 12 8.8 L 10.1 8.7 L 8.3 8.5 L 6.7 8.1 L 5.4 7.7 L 4.3 7.1 L 3.7 6.5 L 3.5 5.8 M 20.5 12.2 L 20.3 12.9 L 19.7 13.5 L 18.6 14.1 L 17.3 14.5 L 15.7 14.9 L 13.9 15.1 L 12 15.2 L 10.1 15.1 L 8.3 14.9 L 6.7 14.5 L 5.4 14.1 L 4.3 13.5 L 3.7 12.9 L 3.5 12.2",
    P_SHELL[] = "R 1.5 3 21 18 2.5",
    P_PROMPT[] = "W 2 M 5.5 8 L 9.5 12 L 5.5 16 M 12 16 L 17.5 16",
    P_PAGE[] = "W 1.6 M 14 2.5 L 4.5 2.5 L 4.5 21.5 L 19.5 21.5 L 19.5 8 L 14 2.5 L 14 8 L 19.5 8",
    P_LINES[] = "W 1.6 M 8 12.5 L 16 12.5 M 8 16.5 L 14 16.5",
    P_ZIP[] = "W 2 M 12 2.5 L 12 5 M 12 7.5 L 12 10 R 9.8 12 4.4 6 1",
    P_PLAY[] = "F M 9 7 L 17.5 12 L 9 17 L 9 7",
    P_NOTE[] = "W 2 M 9.5 17.5 L 9.5 5 L 19.5 3 L 19.5 15.5 M 9.5 8.5 L 19.5 6.5 D 6.7 17.8 3.2 D 16.7 15.8 3.2",
    P_LOCK[] = "R 4.5 10 15 11.5 2 W 2.2 M 7.5 10 L 7.5 6.5 L 9 3.8 L 12 2.7 L 15 3.8 L 16.5 6.5 L 16.5 10",
    P_WINDOW[] = "W 1.8 M 2.5 4 L 21.5 4 L 21.5 20 L 2.5 20 L 2.5 4 M 2.5 8.5 L 21.5 8.5",
    P_GIT[] = "F M 12 1 L 23 12 L 12 23 L 1 12 L 12 1",
    P_BRANCH[] = "W 1.7 M 9.5 6.5 L 9.5 17 M 9.5 9 L 15 13 D 9.5 7 2 D 9.5 17 2 D 15.2 13 2",
    P_VUE[] = "F M 1 3 L 8 3 L 12 10 L 16 3 L 23 3 L 12 22 L 1 3",
    P_VUE2[] = "F M 6 3 L 9.6 3 L 12 7.2 L 14.4 3 L 18 3 L 12 13.4 L 6 3",
    P_FOLDER[] = "F M 1.5 19.5 L 1.5 4 L 9.3 4 L 11.6 6.6 L 22.5 6.6 L 22.5 19.5 L 1.5 19.5",
    P_FOLDER2[] = "F M 1.5 19 L 1.5 4 L 9 4 L 11.3 6.5 L 20 6.5 L 20 9.5 L 5.6 9.5 L 1.5 19 M 2.7 20 L 6.6 11 L 23.5 11 L 19.8 20 L 2.7 20";

typedef struct { char kind; float a[5]; } Shape;       /* 'l' line, 'c' ring, 'd' dot, 'r' box, 'e' side of a filled outline */
static BYTE *icon_mask(const char *path, int size)     /* how much of every dot is covered, worked out once per icon and size */
{
    static struct { const char *path; int size; BYTE *m; } kept[160]; static int next; static Shape s[400];
    int i, n = 0, x, y, fill = 0; const char *p = path; char *e; float w = 1.6f, k = size / 24.0f, px0 = 0, py0 = 0; BYTE *m;
    for (i = 0; i < 160 && kept[i].path; i++) if (kept[i].path == path && kept[i].size == size) return kept[i].m;
    while (*p && n < 399) {
        char c = *p++; float v[5]; int need = c == 'M' || c == 'L' ? 2 : c == 'C' || c == 'D' ? 3 : c == 'R' ? 5 : c == 'W' ? 1 : 0; for (i = 0; i < need; i++) { v[i] = (float)strtod(p, &e); p = e; }
        if (c == 'W') w = v[0]; else if (c == 'F') fill = 1; else if (c == 'S') fill = 0;
        else if (c == 'M' || c == 'L') {
            float qx = v[0] * k, qy = v[1] * k; if (c == 'L') { Shape *q = s + n++; q->kind = fill ? 'e' : 'l'; q->a[0] = px0; q->a[1] = py0; q->a[2] = qx; q->a[3] = qy; q->a[4] = w * k / 2 < 0.55f ? 0.55f : w * k / 2; } px0 = qx; py0 = qy;
        } else if (need) { Shape *q = s + n++; for (i = 0; i < need; i++) q->a[i] = v[i] * k; q->kind = c == 'C' ? 'c' : c == 'D' ? 'd' : 'r'; if (c == 'C') q->a[3] = w * k / 2 < 0.55f ? 0.55f : w * k / 2; }
        while (*p == ' ') p++;
    }
    for (i = 0; i < n; i++) if (s[i].kind == 'l') {     /* straight lines go exactly on the dots, so they are not blurred */
        float *a = s[i].a; if (a[0] - a[2] < 0.01f && a[2] - a[0] < 0.01f) a[0] = a[2] = (int)a[0] + 0.5f; if (a[1] - a[3] < 0.01f && a[3] - a[1] < 0.01f) a[1] = a[3] = (int)a[1] + 0.5f;
    }
    m = malloc(size * size);
    for (y = 0; y < size; y++) for (x = 0; x < size; x++) {
        int j, hits = 0;
        for (j = 0; j < 16; j++) {
            float fx = x + (j & 3) * 0.25f + 0.125f, fy = y + (j >> 2) * 0.25f + 0.125f; int in = 0, odd = 0;
            for (i = 0; i < n && !in; i++) {
                float *a = s[i].a, dx, dy, t, d;
                switch (s[i].kind) {
                case 'l': dx = a[2] - a[0]; dy = a[3] - a[1]; d = dx * dx + dy * dy; t = d > 0 ? ((fx - a[0]) * dx + (fy - a[1]) * dy) / d : 0; t = t < 0 ? 0 : t > 1 ? 1 : t; dx = fx - a[0] - t * dx; dy = fy - a[1] - t * dy; in = dx * dx + dy * dy <= a[4] * a[4]; break;
                case 'c': dx = fx - a[0]; dy = fy - a[1]; d = dx * dx + dy * dy; in = d <= (a[2] + a[3]) * (a[2] + a[3]) && d >= (a[2] - a[3]) * (a[2] - a[3]); break;
                case 'd': dx = fx - a[0]; dy = fy - a[1]; in = dx * dx + dy * dy <= a[2] * a[2]; break;
                case 'r': dx = fx < a[0] + a[4] ? a[0] + a[4] - fx : fx > a[0] + a[2] - a[4] ? fx - a[0] - a[2] + a[4] : 0; dy = fy < a[1] + a[4] ? a[1] + a[4] - fy : fy > a[1] + a[3] - a[4] ? fy - a[1] - a[3] + a[4] : 0; in = dx * dx + dy * dy <= a[4] * a[4]; break;
                default: if ((a[1] > fy) != (a[3] > fy) && fx < a[0] + (fy - a[1]) * (a[2] - a[0]) / (a[3] - a[1])) odd ^= 1;
                }
            }
            hits += in || odd;
        }
        m[y * size + x] = (BYTE)(hits * 255 / 16);
    }
    for (i = 0; i < 160 && kept[i].path; i++) ; if (i == 160) { i = next; next = (next + 1) % 160; free(kept[i].m); } kept[i].path = path; kept[i].size = size; kept[i].m = m; return m;
}
static void shape(const char *path, COLORREF c, int x, int y, int size)
{
    BYTE *m = icon_mask(path, size); int i, j, r = GetRValue(c), g = GetGValue(c), b = GetBValue(c); RECT v; GdiFlush();
    if (GetClipBox(back, &v) < 2) return; if (v.right > W) v.right = W; if (v.bottom > H) v.bottom = H; if (v.left < 0) v.left = 0; if (v.top < 0) v.top = 0;
    for (j = 0; j < size; j++) for (i = 0; i < size; i++) { int k = m[j * size + i]; DWORD *p, q; if (!k || x + i < v.left || x + i >= v.right || y + j < v.top || y + j >= v.bottom) continue; p = px + (y + j) * W + x + i; q = *p; *p = (((q >> 16 & 255) * (255 - k) + r * k) / 255) << 16 | (((q >> 8 & 255) * (255 - k) + g * k) / 255) << 8 | ((q & 255) * (255 - k) + b * k) / 255; }
}
static const char *icon_path(int code) { int i; for (i = 0; icons[i].code; i++) if (icons[i].code == code) return icons[i].path; return 0; }

/* ---------- file and folder icons ---------- */
#define BLUE RGB(66,135,200)
static const struct { const WCHAR *ext; const char *a; COLORREF ca; const char *b; COLORREF cb; const WCHAR *t; COLORREF ct; } marks[] = {
    { L"js mjs cjs", P_TILE, RGB(240,219,79), 0, 0, L"JS", RGB(50,51,48) }, { L"ts mts cts", P_TILE, RGB(49,120,198), 0, 0, L"TS", C_WHITE }, { L"jsx tsx", P_ATOM, RGB(97,218,251), 0, 0, 0, 0 },
    { L"html htm xhtml", P_SHIELD, RGB(228,77,38), 0, 0, L"5", C_WHITE }, { L"css", P_SHIELD, RGB(38,120,220), 0, 0, L"3", C_WHITE }, { L"scss sass less", P_SHIELD, RGB(205,103,153), 0, 0, L"S", C_WHITE },
    { L"json jsonc json5 map webmanifest", P_BRACES, RGB(240,205,80), 0, 0, 0, 0 }, { L"php phtml", P_OVAL, RGB(119,123,180), 0, 0, L"php", C_WHITE }, { L"py pyw", P_TILE, RGB(55,118,171), 0, 0, L"Py", RGB(255,212,59) },
    { L"c", P_TILE, RGB(92,140,200), 0, 0, L"C", C_WHITE }, { L"h hpp hxx", P_TILE, RGB(130,100,180), 0, 0, L"H", C_WHITE }, { L"cpp cc cxx", P_TILE, RGB(0,89,156), 0, 0, L"C+", C_WHITE }, { L"cs csx", P_TILE, RGB(104,33,122), 0, 0, L"C#", C_WHITE },
    { L"java jar class", P_TILE, RGB(200,70,50), 0, 0, L"J", C_WHITE }, { L"kt kts", P_TILE, RGB(127,82,255), 0, 0, L"K", C_WHITE }, { L"go", P_TILE, RGB(0,150,190), 0, 0, L"Go", C_WHITE }, { L"rs", P_TILE, RGB(190,100,50), 0, 0, L"R", C_WHITE }, { L"rb", P_TILE, RGB(180,40,35), 0, 0, L"Rb", C_WHITE }, { L"dart", P_TILE, RGB(1,117,194), 0, 0, L"D", C_WHITE }, { L"an", P_TILE, RGB(15,140,115), 0, 0, L"An", C_WHITE }, { L"swift", P_TILE, RGB(240,81,56), 0, 0, L"S", C_WHITE },
    { L"vue", P_VUE, RGB(65,184,131), P_VUE2, RGB(53,73,94), 0, 0 }, { L"md markdown mdx", P_SHELL, BLUE, 0, 0, L"M\x2193", C_WHITE }, { L"sql db sqlite sqlite3 db3", P_DATA, RGB(225,90,130), P_DATA2, C_SIDE, 0, 0 },
    { L"ps1 psm1 psd1", P_SHELL, RGB(45,95,175), P_PROMPT, C_WHITE, 0, 0 }, { L"bat cmd sh bash zsh", P_SHELL, RGB(75,140,70), P_PROMPT, C_WHITE, 0, 0 }, { L"xml xaml csproj sln config", P_CODE, RGB(227,121,51), 0, 0, 0, 0 },
    { L"png jpg jpeg gif ico webp bmp avif svg", P_PICTURE, RGB(170,125,215), 0, 0, 0, 0 }, { L"mp4 m4v webm mov avi mkv", P_SHELL, RGB(200,80,80), P_PLAY, C_WHITE, 0, 0 }, { L"mp3 wav ogg m4a flac", P_NOTE, RGB(225,120,180), 0, 0, 0, 0 },
    { L"yml yaml toml ini conf cfg properties editorconfig", P_COG, RGB(150,160,175), 0, 0, 0, 0 }, { L"env pem key crt lock", P_LOCK, RGB(222,184,80), 0, 0, 0, 0 }, { L"gitignore gitattributes gitmodules gitkeep gitconfig diff patch", P_GIT, RGB(240,80,50), P_BRANCH, C_WHITE, 0, 0 },
    { L"zip rar 7z gz tar", P_PAGE, RGB(222,170,80), P_ZIP, RGB(222,170,80), 0, 0 }, { L"pdf", P_TILE, RGB(200,45,40), 0, 0, L"P", C_WHITE }, { L"doc docx", P_TILE, RGB(43,87,154), 0, 0, L"W", C_WHITE }, { L"xls xlsx csv tsv", P_TILE, RGB(33,115,70), 0, 0, L"X", C_WHITE },
    { L"dockerfile containerfile", P_TILE, RGB(35,140,225), 0, 0, L"Do", C_WHITE },
    { L"mk mak make cmake", P_TILE, RGB(110,120,135), 0, 0, L"Mk", C_WHITE },
    { L"lua luau", P_TILE, RGB(40,60,160), 0, 0, L"Lu", C_WHITE },
    { L"pl pm", P_TILE, RGB(70,90,150), 0, 0, L"Pl", C_WHITE },
    { L"r rmd", P_TILE, RGB(40,105,180), 0, 0, L"R", C_WHITE },
    { L"scala sbt", P_TILE, RGB(200,50,45), 0, 0, L"Sc", C_WHITE },
    { L"groovy gradle", P_TILE, RGB(70,130,160), 0, 0, L"Gr", C_WHITE },
    { L"m mm", P_TILE, RGB(70,130,220), 0, 0, L"M", C_WHITE },
    { L"ex exs", P_TILE, RGB(110,75,130), 0, 0, L"Ex", C_WHITE },
    { L"hs", P_TILE, RGB(95,80,135), 0, 0, L"Hs", C_WHITE },
    { L"zig", P_TILE, RGB(200,130,30), 0, 0, L"Z", C_WHITE },
    { L"sol", P_TILE, RGB(90,100,120), 0, 0, L"So", C_WHITE },
    { L"graphql gql", P_TILE, RGB(215,40,150), 0, 0, L"Gq", C_WHITE },
    { L"proto", P_TILE, RGB(80,140,90), 0, 0, L"Pb", C_WHITE },
    { L"prisma", P_TILE, RGB(60,80,110), 0, 0, L"Pr", C_WHITE },
    { L"tf tfvars hcl", P_TILE, RGB(125,80,200), 0, 0, L"Tf", C_WHITE },
    { L"log", P_TILE, RGB(110,125,140), 0, 0, L"Lg", C_WHITE },
    { L"ttf otf woff woff2", P_TILE, RGB(120,130,145), 0, 0, L"A", C_WHITE }, { L"exe dll msi", P_WINDOW, RGB(110,170,220), 0, 0, 0, 0 }, { 0, P_PAGE, RGB(150,160,170), P_LINES, RGB(150,160,170), 0, 0 } };
static void badge(const WCHAR *name, int x, int y, int h)
{
    const WCHAR *dot = name ? wcsrchr(name, '.') : 0; int i, s = S(16), k = y + (h - s) / 2;
    int lang = name ? lang_of(name) : 0, n = 0; const WCHAR *e = langs[lang].ext;
    for (i = 0; marks[i].ext; i++) if (dot && list_has(marks[i].ext, dot + 1, lstrlenW(dot + 1), 1)) break;
    if (!marks[i].ext && lang) { while (e[n] && e[n] != ' ') n++; for (i = 0; marks[i].ext; i++) if (list_has(marks[i].ext, e, n, 1)) break; }      /* Dockerfile, .env.local, .bashrc */
    shape(marks[i].a, marks[i].ca, x, k, s); if (marks[i].b) shape(marks[i].b, marks[i].cb, x, k, s);
    if (marks[i].t) text(F_MARK, marks[i].ct, x - S(4), k, s + S(8), s, marks[i].t, -1, DT_CENTER | DT_NOCLIP);
}
static void folder_icon(const WCHAR *name, int open, int x, int y, int h)
{
    COLORREF c = RGB(220,180,103); int s = S(16);
    if (!lstrcmpiW(name, L"node_modules")) c = RGB(125,170,80); else if (*name == '.' || !lstrcmpiW(name, L"dist") || !lstrcmpiW(name, L"build") || !lstrcmpiW(name, L"bin") || !lstrcmpiW(name, L"obj")) c = RGB(140,150,160); else if (!lstrcmpiW(name, L"src") || !lstrcmpiW(name, L"app") || !lstrcmpiW(name, L"lib")) c = RGB(80,160,215); else if (!lstrcmpiW(name, L"images") || !lstrcmpiW(name, L"img") || !lstrcmpiW(name, L"assets") || !lstrcmpiW(name, L"public")) c = RGB(165,130,210);
    shape(open ? P_FOLDER2 : P_FOLDER, c, x, y + (h - s) / 2, s);
}
