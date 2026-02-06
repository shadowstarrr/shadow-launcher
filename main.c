#include <X11/Xlib.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "config.h"
#include <dirent.h>
#include <unistd.h>
#include <limits.h>
#include <sys/types.h>
#include <ctype.h>
#include <Imlib2.h>
#include <librsvg-2.0/librsvg/rsvg.h>
#include <cairo/cairo.h>
#include <glib-object.h>

static char *dup_trimmed(const char *s)
{
    if (!s)
        return NULL;

    char *out = strdup(s);
    if (!out)
        return NULL;

    char *start = out;
    while (*start == ' ' || *start == '\t' || *start == '\n' || *start == '\r')
        start++;

    char *end = out + strlen(out);
    while (end > start &&
           (end[-1] == ' ' || end[-1] == '\t' || end[-1] == '\n' || end[-1] == '\r'))
        end--;

    *end = '\0';
    if (start != out)
        memmove(out, start, (size_t)(end - start + 1));

    return out;
}

static char *strip_field_codes(const char *exec)
{
    if (!exec)
        return NULL;

    size_t len = strlen(exec);
    char *out = malloc(len + 1);
    if (!out)
        return NULL;

    size_t j = 0;
    for (size_t i = 0; i < len; i++)
    {
        if (exec[i] == '%' && exec[i + 1] != '\0')
        {
            i++;
            continue;
        }
        out[j++] = exec[i];
    }
    out[j] = '\0';
    return out;
}

static int split_exec_args(const char *s, char ***argv_out)
{
    if (!s || !argv_out)
        return 0;

    int argc = 0;
    int cap = 8;
    char **argv = malloc((size_t)cap * sizeof(char *));
    if (!argv)
        return 0;

    const char *p = s;
    while (*p)
    {
        while (*p && isspace((unsigned char)*p))
            p++;
        if (!*p)
            break;

        char quote = 0;
        if (*p == '"' || *p == '\'')
            quote = *p++;

        const char *start = p;
        while (*p)
        {
            if (quote)
            {
                if (*p == quote)
                    break;
            }
            else if (isspace((unsigned char)*p))
            {
                break;
            }
            p++;
        }

        size_t n = (size_t)(p - start);
        char *arg = malloc(n + 1);
        if (!arg)
            break;
        memcpy(arg, start, n);
        arg[n] = '\0';

        if (argc == cap)
        {
            cap *= 2;
            char **next = realloc(argv, (size_t)cap * sizeof(char *));
            if (!next)
            {
                free(arg);
                break;
            }
            argv = next;
        }
        argv[argc++] = arg;

        if (quote && *p == quote)
            p++;
    }

    if (argc == 0)
    {
        free(argv);
        return 0;
    }

    argv = realloc(argv, (size_t)(argc + 1) * sizeof(char *));
    argv[argc] = NULL;
    *argv_out = argv;
    return argc;
}

DesktopEntry *parse_desktop(const char *path)
{
    FILE *fp = fopen(path, "r");
    if (!fp)
        return NULL;

    DesktopEntry *e = calloc(1, sizeof(DesktopEntry));
    char line[512];

    while (fgets(line, sizeof(line), fp))
    {
        if (strncmp(line, "Name=", 5) == 0)
            e->name = dup_trimmed(line + 5);

        else if (strncmp(line, "Exec=", 5) == 0)
            e->exec = dup_trimmed(line + 5);

        else if (strncmp(line, "Icon=", 5) == 0)
            e->icon = dup_trimmed(line + 5);
    }

    fclose(fp);
    return e;
}

char *get_icon(const char *icon_name)
{
    if (!icon_name || !*icon_name)
        return NULL;

    /* 1. Já é um path absoluto */
    if (icon_name[0] == '/' && access(icon_name, R_OK) == 0)
        return strdup(icon_name);

    char path[512];

    /* 2. Resolver via temas */
    for (int d = 0; icon_dirs[d]; d++)
    {
        for (int t = 0; themes[t]; t++)
        {
            for (int s = 0; sizes[s]; s++)
            {
                if (strchr(icon_name, '.') != NULL)
                {
                    snprintf(path, sizeof(path),
                             "%s/%s/%s/apps/%s",
                             icon_dirs[d],
                             themes[t],
                             sizes[s],
                             icon_name);

                    if (access(path, R_OK) == 0)
                        return strdup(path);
                }

                for (int e = 0; exts[e]; e++)
                {
                    snprintf(path, sizeof(path),
                             "%s/%s/%s/apps/%s.%s",
                             icon_dirs[d],
                             themes[t],
                             sizes[s],
                             icon_name,
                             exts[e]);

                    if (access(path, R_OK) == 0)
                        return strdup(path);
                }
            }
        }
    }

    for (int e = 0; exts[e]; e++)
    {
        snprintf(path, sizeof(path),
                 "/usr/share/pixmaps/%s.%s",
                 icon_name, exts[e]);

        if (access(path, R_OK) == 0)
            return strdup(path);
    }

    if (strchr(icon_name, '.') != NULL)
    {
        snprintf(path, sizeof(path),
                 "/usr/share/pixmaps/%s",
                 icon_name);

        if (access(path, R_OK) == 0)
            return strdup(path);
    }

    return NULL;
}

char *read_file(const char *path)
{
    FILE *fp = fopen(path, "r");
    if (!fp)
        return NULL;

    fseek(fp, 0, SEEK_END);
    long size = ftell(fp);
    rewind(fp);

    char *buf = malloc(size + 1);
    if (!buf)
        return NULL;

    fread(buf, 1, size, fp);
    buf[size] = '\0';

    fclose(fp);
    return buf;
}

int EndsWith(const char *str, const char *suffix)
{
    if (!str || !suffix)
        return 0;
    size_t lenstr = strlen(str);
    size_t lensuffix = strlen(suffix);
    if (lensuffix > lenstr)
        return 0;
    return strncmp(str + lenstr - lensuffix, suffix, lensuffix) == 0;
}

int isInside_Button(Button *btn, int mx, int my)
{
    return mx >= btn->x && mx <= btn->x + btn->w &&
           my >= btn->y && my <= btn->y + btn->h;
}

int isInside_Button_Scroll(Button *btn, int mx, int my, int scroll_y)
{
    int y = btn->y - scroll_y;
    return mx >= btn->x && mx <= btn->x + btn->w &&
           my >= y && my <= y + btn->h;
}

void draw_button(Display *dpy, Window win, GC gc, AppButton *ab, int scroll_y)
{
    Button *btn = &ab->btn;
    int y = btn->y - scroll_y;

    if (y + btn->h < 0 || y > 300)
        return;

    unsigned long bg;

    if (btn->pressed)
        bg = 0xaaaaaa;
    else if (btn->hovered)
        bg = 0xcccccc;
    else
        bg = 0xffffff;

    XSetForeground(dpy, gc, bg);
    XFillRectangle(dpy, win, gc,
                   btn->x, y,
                   btn->w, btn->h);

    XSetForeground(dpy, gc, 0x000000);
    XDrawRectangle(dpy, win, gc,
                   btn->x, y,
                   btn->w, btn->h);

    int icon_x = btn->x + (btn->w - ab->icon.w) / 2;
    int icon_y = y + 6;
    XCopyArea(dpy, ab->icon.pm, win, gc, 0, 0,
              ab->icon.w, ab->icon.h, icon_x, icon_y);

    int tx = btn->x + 6;
    int ty = y + btn->h - 8;

    XDrawString(dpy, win, gc,
                tx, ty,
                btn->label,
                strlen(btn->label));
}

static int render_svg_to_png(const char *svg_path, const char *png_path, int size)
{
    GError *err = NULL;
    RsvgHandle *handle = rsvg_handle_new_from_file(svg_path, &err);
    if (!handle)
        return 0;

    double src_w = 0.0;
    double src_h = 0.0;
    if (!rsvg_handle_get_intrinsic_size_in_pixels(handle, &src_w, &src_h))
    {
        src_w = size;
        src_h = size;
    }
    if (src_w <= 0.0)
        src_w = size;
    if (src_h <= 0.0)
        src_h = size;

    double scale_x = (double)size / src_w;
    double scale_y = (double)size / src_h;
    double scale = scale_x < scale_y ? scale_x : scale_y;
    int out_w = (int)(src_w * scale);
    int out_h = (int)(src_h * scale);
    if (out_w <= 0 || out_h <= 0)
    {
        g_object_unref(handle);
        return 0;
    }

    cairo_surface_t *surface = cairo_image_surface_create(CAIRO_FORMAT_ARGB32, out_w, out_h);
    cairo_t *cr = cairo_create(surface);
    cairo_scale(cr, scale, scale);

    RsvgRectangle viewport = {0, 0, src_w, src_h};
    if (!rsvg_handle_render_document(handle, cr, &viewport, &err))
    {
        cairo_destroy(cr);
        cairo_surface_destroy(surface);
        g_object_unref(handle);
        return 0;
    }

    cairo_destroy(cr);
    cairo_status_t st = cairo_surface_write_to_png(surface, png_path);
    cairo_surface_destroy(surface);
    g_object_unref(handle);

    return st == CAIRO_STATUS_SUCCESS;
}

static int load_icon_pixmap(Display *dpy, Window win, const char *path, int size, IconImage *out)
{
    if (!path || !out)
        return 0;

    char tmp_png[] = "/tmp/launcher-icon-XXXXXX.png";
    const char *load_path = path;

    if (EndsWith(path, ".svg"))
    {
        int fd = mkstemps(tmp_png, 4);
        if (fd < 0)
            return 0;
        close(fd);

        if (!render_svg_to_png(path, tmp_png, size))
        {
            unlink(tmp_png);
            return 0;
        }
        load_path = tmp_png;
    }

    Imlib_Image img = imlib_load_image(load_path);
    if (load_path == tmp_png)
        unlink(tmp_png);
    if (!img)
        return 0;

    imlib_context_set_image(img);
    int w = imlib_image_get_width();
    int h = imlib_image_get_height();
    if (w <= 0 || h <= 0)
    {
        imlib_free_image();
        return 0;
    }

    int out_w = size;
    int out_h = size;

    Pixmap pm = XCreatePixmap(dpy, win, out_w, out_h,
                              DefaultDepth(dpy, DefaultScreen(dpy)));
    imlib_context_set_display(dpy);
    imlib_context_set_visual(DefaultVisual(dpy, DefaultScreen(dpy)));
    imlib_context_set_colormap(DefaultColormap(dpy, DefaultScreen(dpy)));
    imlib_context_set_drawable(pm);
    imlib_render_image_on_drawable_at_size(0, 0, out_w, out_h);
    imlib_free_image();

    out->pm = pm;
    out->w = out_w;
    out->h = out_h;
    return 1;
}

int main(void)
{
    struct dirent *dir;
    Display *display;
    Window window;
    int screen;
    DIR *d;
    GC gc;
    AppButton *buttons = NULL;
    int button_count = 0;
    int button_cap = 0;
    int scroll_y = 0;
    int content_h = 0;

    display = XOpenDisplay(NULL);
    if (!display)
    {
        printf("Erro ao abrir display\n");
        return 1;
    }

    screen = DefaultScreen(display);

    window = XCreateSimpleWindow(
        display,
        RootWindow(display, screen),
        100, 100,
        400, 300,
        1,
        BlackPixel(display, screen),
        WhitePixel(display, screen));

    XSelectInput(display, window,
                 ExposureMask |
                     ButtonPressMask |
                     ButtonReleaseMask |
                     PointerMotionMask);

    XMapWindow(display, window);

    gc = XCreateGC(display, window, 0, NULL);

    {
        const char *home = getenv("HOME");
        char home_apps[512];
        if (home)
        {
            snprintf(home_apps, sizeof(home_apps), "%s/.local/share/applications/", home);
            dirs[2] = home_apps;
        }

        int pad_x = 20;
        int pad_y = 20;
        int w = 110;
        int h = 120;
        int gap_x = 12;
        int gap_y = 12;
        int cols = MENU_GRID_COLUMNS;

        for (int di = 0; dirs[di]; di++)
        {
            d = opendir(dirs[di]);
            if (!d)
                continue;

            while ((dir = readdir(d)) != NULL)
            {
                if (!EndsWith(dir->d_name, ".desktop"))
                    continue;

                char path[512];
                snprintf(path, sizeof(path),
                         "%s%s",
                         dirs[di],
                         dir->d_name);

                DesktopEntry *parsed = parse_desktop(path);
                if (!parsed || !parsed->name)
                    continue;

                char *icon_path = get_icon(parsed->icon);
                if (!icon_path)
                    icon_path = strdup(FALLBACK_ICON);

                IconImage icon = {0};
                if (!load_icon_pixmap(display, window, icon_path, MENU_ICONS_SIZE, &icon))
                {
                    free(icon_path);
                    continue;
                }

                if (button_count == button_cap)
                {
                    int new_cap = button_cap == 0 ? 32 : button_cap * 2;
                    AppButton *next = realloc(buttons, new_cap * sizeof(AppButton));
                    if (!next)
                    {
                        free(icon_path);
                        if (icon.pm)
                            XFreePixmap(display, icon.pm);
                        continue;
                    }
                    buttons = next;
                    button_cap = new_cap;
                }

                int row = button_count / cols;
                int col = button_count % cols;
                int x = pad_x + col * (w + gap_x);
                int y = pad_y + row * (h + gap_y);

                buttons[button_count].btn = (Button){x, y, w, h, 0, 0, strdup(parsed->name)};
                buttons[button_count].icon = icon;
                buttons[button_count].exec = parsed->exec ? strdup(parsed->exec) : NULL;
                button_count++;

                free(icon_path);
            }
            closedir(d);
        }

        if (button_count > 0)
        {
            int rows = (button_count + cols - 1) / cols;
            content_h = pad_y * 2 + rows * h + (rows - 1) * gap_y;
        }
    }

    while (1)
    {
        XEvent ev;
        XNextEvent(display, &ev);

        if (ev.type == Expose)
        {
            for (int i = 0; i < button_count; i++)
                draw_button(display, window, gc, &buttons[i], scroll_y);
        }

        if (ev.type == MotionNotify)
        {
            int changed = 0;
            for (int i = 0; i < button_count; i++)
            {
                int hover = isInside_Button_Scroll(&buttons[i].btn,
                                                   ev.xmotion.x,
                                                   ev.xmotion.y,
                                                   scroll_y);
                if (hover != buttons[i].btn.hovered)
                {
                    buttons[i].btn.hovered = hover;
                    changed = 1;
                }
            }
            if (changed)
                XClearArea(display, window, 0, 0, 0, 0, True);
        }

        if (ev.type == ButtonPress)
        {
            if (ev.xbutton.button == Button4 || ev.xbutton.button == Button5)
            {
                int view_h = 300;
                int max_scroll = content_h > view_h ? (content_h - view_h) : 0;
                int step = 24;

                if (ev.xbutton.button == Button4)
                    scroll_y -= step;
                else
                    scroll_y += step;

                if (scroll_y < 0)
                    scroll_y = 0;
                if (scroll_y > max_scroll)
                    scroll_y = max_scroll;

                XClearArea(display, window, 0, 0, 0, 0, True);
                continue;
            }

            for (int i = 0; i < button_count; i++)
            {
                if (isInside_Button_Scroll(&buttons[i].btn,
                                           ev.xbutton.x,
                                           ev.xbutton.y,
                                           scroll_y))
                {
                    buttons[i].btn.pressed = 1;
                    XClearArea(display, window, 0, 0, 0, 0, True);
                }
            }
        }

        if (ev.type == ButtonRelease)
        {
            for (int i = 0; i < button_count; i++)
            {
                if (buttons[i].btn.pressed &&
                    isInside_Button_Scroll(&buttons[i].btn,
                                           ev.xbutton.x,
                                           ev.xbutton.y,
                                           scroll_y))
                {
                    if (buttons[i].exec)
                    {
                        pid_t pid = fork();
                        if (pid == 0)
                        {
                            char *clean = strip_field_codes(buttons[i].exec);
                            char **argv = NULL;
                            if (clean && split_exec_args(clean, &argv) > 0)
                                execvp(argv[0], argv);
                            _exit(1);
                        }
                    }
                    printf("Botao clicado: %s\n", buttons[i].btn.label);
                    return 0;
                }

                buttons[i].btn.pressed = 0;
            }
            XClearArea(display, window, 0, 0, 0, 0, True);
        }
    }

    XFreeGC(display, gc);
    XCloseDisplay(display);
    return 0;
}
