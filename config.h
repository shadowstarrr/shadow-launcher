#ifndef CONFIG_H
#define CONFIG_H

// ================= DISPLAY =================
#define SCREEN_WIDTH 240
#define SCREEN_HEIGHT 240

#define DISPLAY_DRIVER_ST7789
// #define DISPLAY_DRIVER_SSD1306

// ================= CORES =================
#define COLOR_BG 0x0000       // Preto
#define COLOR_PRIMARY 0xFFFF  // Branco
#define COLOR_ACCENT 0x07E0   // Verde estilo iOS
#define COLOR_DISABLED 0x8410 // Cinza

// ================= FONTES =================
#define FONT_DEFAULT_SIZE 2
#define FONT_TITLE_SIZE 3
#define FONT_ICON_SIZE 4

// ================= MENU =================
#define MENU_MAX_ITEMS 8
#define MENU_ICONS_SIZE 48
#define MENU_GRID_COLUMNS 3

#define MENU_ANIMATION_SPEED 8 // quanto maior, mais lento
#define MENU_SMOOTH_SCROLL 1   // 0 = off | 1 = on

// ================= INPUT =================
#define INPUT_BUTTONS
// #define INPUT_TOUCH
// #define INPUT_ENCODER

// ================= PERFORMANCE =================
#define ENABLE_ANIMATIONS 1
#define TARGET_FPS 60

// ================= DEBUG =================
#define ENABLE_DEBUG 0

#define FALLBACK_ICON "notfounded.png"

static const char *icon_dirs[] = {
    "/usr/share/icons",
    NULL};

const char *themes[] = {
    "Papirus",
    "Adwaita",
    "hicolor",
    NULL};

const char *sizes[] = {
    "scalable",
    "256x256",
    "128x128",
    "64x64",
    "48x48",
    "32x32",
    "24x24",
    "16x16",
    NULL};

static const char *exts[] = {
    "png",
    "svg",
    "xpm",
    NULL};

const char *dirs[] = {
    "/usr/share/applications/",
    "/usr/local/share/applications/",
    NULL,
    NULL,
};

#endif

typedef struct
{
    int x, y;
    int w, h;
    int hovered;
    int pressed;
    char *label;
} Button;

typedef struct
{
    char *name;
    char *exec;
    char *icon;
    char *categories;
} DesktopEntry;

typedef struct
{
    Pixmap pm;
    int w;
    int h;
} IconImage;

typedef struct
{
    Button btn;
    IconImage icon;
    char *exec;
} AppButton;
