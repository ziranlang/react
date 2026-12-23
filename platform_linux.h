#include "platform/posix/network.h"
#include <locale.h>
#include <sys/utsname.h>
#include <gtk/gtk.h>

/* 1 for a dark desktop, 0 for a light one. GTK reads the desktop's preference. A
   headless host has no system appearance, matching React Native's nullable result. */
static int system_dark(void) {
  if (!gtk_init_check(NULL, NULL)) {
    return -1;
  }
  g_main_context_iteration(NULL, FALSE);
  GtkSettings *settings = gtk_settings_get_default();
  if (!settings) {
    return -1;
  }
  gboolean prefer_dark = FALSE;
  gchar *theme = NULL;
  g_object_get(settings, "gtk-application-prefer-dark-theme", &prefer_dark,
               "gtk-theme-name", &theme, NULL);
  gchar *lower = theme ? g_ascii_strdown(theme, -1) : NULL;
  int dark = prefer_dark || (lower && strstr(lower, "-dark"));
  g_free(lower);
  g_free(theme);
  return dark;
}

static int system_right_to_left(void) {
  return gtk_get_locale_direction() == GTK_TEXT_DIR_RTL;
}

/* The language and region of the system's own texts, such as de_CH. */
static void system_language(char *name, size_t size) {
  /* POSIX adds an encoding and a variant: de_CH.UTF-8@euro. */
  const char *locale = setlocale(LC_MESSAGES, NULL);
  snprintf(name, size, "%.*s", (int)strcspn(locale, ".@"), locale);
  if (!strcmp(name, "C") || !strcmp(name, "POSIX") || strchr(name, '/')) {
    snprintf(name, size, "en_US");
  }
}

/* The fields that name the system in JSON, or 0 when it can't be asked. */
static int system_version(char *fields, size_t size) {
  struct utsname os;
  if (uname(&os)) {
    return 0;
  }
  snprintf(fields, size, "\"os\":\"linux\",\"version\":\"%.64s\"", os.release);
  return 1;
}
