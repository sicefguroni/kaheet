#include "ui/theme.h"

#include <stdio.h>
#include <string.h>
#include <stdlib.h>

const Color UI_BG       = { 0x0A, 0x16, 0x24, 255 };
const Color UI_BAR      = { 0x05, 0x0D, 0x16, 255 };
const Color UI_SURFACE  = { 0x13, 0x28, 0x3F, 255 };
const Color UI_ACCENT   = { 0x4C, 0xC9, 0xF0, 255 };
const Color UI_OK       = { 0x5E, 0xF3, 0x8C, 255 };
const Color UI_GOLD     = { 0xFF, 0xD1, 0x66, 255 };
const Color UI_DANGER   = { 0xF8, 0x86, 0x87, 255 };
const Color UI_MUTED    = { 0x24, 0x40, 0x5F, 255 };
const Color UI_TEXT     = { 0xF4, 0xF7, 0xFA, 255 };
const Color UI_TEXT_DIM = { 0x8F, 0xA6, 0xBF, 255 };

const Color UI_TILE[4] = {
  { 0xB4, 0x23, 0x2F, 255 },
  { 0x1D, 0x58, 0xB8, 255 },
  { 0xF2, 0xC2, 0x30, 255 },
  { 0x1F, 0x7A, 0x45, 255 }
};

const Color UI_TILE_TEXT[4] = {
  { 0xFF, 0xFF, 0xFF, 255 },
  { 0xFF, 0xFF, 0xFF, 255 },
  { 0x05, 0x0D, 0x16, 255 },
  { 0xFF, 0xFF, 0xFF, 255 }
};

static UiFonts g_fonts;
static bool g_loaded = false;

static bool load_font_size(Font *out, const char *filename,
                           int px, int filter) {
  const char *app_dir = GetApplicationDirectory();
  char path[512];

  *out = (Font){ 0 };

  const char *prefixes[3] = {
    "%sassets/fonts/%s",
    "%s../assets/fonts/%s",
    "assets/fonts/%s"
  };

  for (int p = 0; p < 3; p++) {
    int written;

    if (p < 2) {
      written = snprintf(path, sizeof path,
                         prefixes[p], app_dir, filename);
    } else {
      written = snprintf(path, sizeof path,
                         prefixes[p], filename);
    }

    if (written < 0 || (size_t)written >= sizeof path) {
      continue;
    }

    if (!FileExists(path)) {
      continue;
    }

    Font font = LoadFontEx(path, px, NULL, 0);

    if (IsFontValid(font)) {
      SetTextureFilter(font.texture, filter);
      *out = font;
      return true;
    }
  }

  return false;
}

static void unload_if_custom(Font *f) {
  Font def = GetFontDefault();
  if (IsFontValid(*f) && f->texture.id != def.texture.id) {
    UnloadFont(*f);
  }
  *f = (Font){ 0 };
}

bool ui_theme_load(void) {
  if (g_loaded) {
    return true;
  }

  memset(&g_fonts, 0, sizeof g_fonts);

  bool success =
    load_font_size(&g_fonts.sm, "PixelifySans-Regular.ttf",
                   24, TEXTURE_FILTER_POINT) &&
    load_font_size(&g_fonts.md, "PixelifySans-Bold.ttf",
                   40, TEXTURE_FILTER_POINT) &&
    load_font_size(&g_fonts.lg, "PixelifySans-Bold.ttf",
                   72, TEXTURE_FILTER_POINT) &&
    load_font_size(&g_fonts.xl, "PixelifySans-Bold.ttf",
                   128, TEXTURE_FILTER_POINT) &&
    load_font_size(&g_fonts.mono_sm, "JetBrainsMono-Regular.ttf",
                   24, TEXTURE_FILTER_BILINEAR) &&
    load_font_size(&g_fonts.mono_md, "JetBrainsMono-Bold.ttf",
                   40, TEXTURE_FILTER_BILINEAR);

  if (!success) {
    unload_if_custom(&g_fonts.sm);
    unload_if_custom(&g_fonts.md);
    unload_if_custom(&g_fonts.lg);
    unload_if_custom(&g_fonts.xl);
    unload_if_custom(&g_fonts.mono_sm);
    unload_if_custom(&g_fonts.mono_md);
    return false;
  }

  g_loaded = true;
  return true;
}

void ui_theme_unload(void) {
  if (!g_loaded) {
    return;
  }
  unload_if_custom(&g_fonts.sm);
  unload_if_custom(&g_fonts.md);
  unload_if_custom(&g_fonts.lg);
  unload_if_custom(&g_fonts.xl);
  unload_if_custom(&g_fonts.mono_sm);
  unload_if_custom(&g_fonts.mono_md);
  g_loaded = false;
}

const UiFonts *ui_fonts(void) {
  return &g_fonts;
}

float ui_sx(float frac) {
  return frac * (float)GetScreenWidth();
}

float ui_sy(float frac) {
  return frac * (float)GetScreenHeight();
}

void ui_text_centered(Font f, float size, const char *s, Vector2 center, Color c) {
  if (!s || s[0] == '\0') {
    return;
  }
  float spacing = size * 0.04f;
  Vector2 m = MeasureTextEx(f, s, size, spacing);
  Vector2 pos = { center.x - m.x * 0.5f, center.y - m.y * 0.5f };
  DrawTextEx(f, s, pos, size, spacing, c);
}

typedef struct {
  char **lines;
  size_t count;
  size_t capacity;
} WrappedText;

static bool wrap_add_line(WrappedText *wrapped) {
  if (wrapped->count == wrapped->capacity) {
    size_t new_capacity = wrapped->capacity == 0
      ? 8
      : wrapped->capacity * 2;

    char **new_lines = realloc(
      wrapped->lines,
      new_capacity * sizeof *new_lines
    );

    if (!new_lines) {
      return false;
    }

    wrapped->lines = new_lines;
    wrapped->capacity = new_capacity;
  }

  wrapped->lines[wrapped->count] = calloc(1, 1);

  if (!wrapped->lines[wrapped->count]) {
    return false;
  }

  wrapped->count++;
  return true;
}

static bool wrap_append(char **line, const char *text, size_t length) {
  size_t current_length = strlen(*line);

  char *new_line = realloc(*line, current_length + length + 1);

  if (!new_line) {
    return false;
  }

  memcpy(new_line + current_length, text, length);
  new_line[current_length + length] = '\0';

  *line = new_line;
  return true;
}

static size_t utf8_char_length(const char *s) {
    const unsigned char *p = (const unsigned char *)s;
    size_t length;

    if (p[0] <= 0x7F) {
        return 1;
    } else if (p[0] >= 0xC2 && p[0] <= 0xDF) {
        length = 2;
    } else if (p[0] >= 0xE0 && p[0] <= 0xEF) {
        length = 3;
    } else if (p[0] >= 0xF0 && p[0] <= 0xF4) {
        length = 4;
    } else {
        return 1;
    }

    for (size_t i = 1; i < length; i++) {
        if (p[i] == '\0' || (p[i] & 0xC0) != 0x80) {
            return 1;
        }
    }

    if ((p[0] == 0xE0 && p[1] < 0xA0) ||
        (p[0] == 0xED && p[1] > 0x9F) ||
        (p[0] == 0xF0 && p[1] < 0x90) ||
        (p[0] == 0xF4 && p[1] > 0x8F)) {
        return 1;
    }

    return length;
}

static void wrap_free(WrappedText *wrapped) {
  for (size_t i = 0; i < wrapped->count; i++) {
    free(wrapped->lines[i]);
  }

  free(wrapped->lines);
  *wrapped = (WrappedText){ 0 };
}

static bool wrap_split_lines(
  Font f,
  float size,
  float spacing,
  const char *s,
  float max_w,
  WrappedText *wrapped
) {
  *wrapped = (WrappedText){ 0 };

  if (!wrap_add_line(wrapped)) {
    wrap_free(wrapped);
    return false;
  }

  const char *p = s;

  while (*p) {
    if (*p == '\n') {
      if (!wrap_add_line(wrapped)) {
        wrap_free(wrapped);
        return false;
      }

      p++;
      continue;
    }

    if (*p == ' ' || *p == '\t') {
      char whitespace = (*p == '\t') ? ' ' : *p;
      char *current = wrapped->lines[wrapped->count - 1];

      if (current[0] != '\0') {
        if (!wrap_append(&current, &whitespace, 1)) {
          wrap_free(wrapped);
          return false;
        }

        wrapped->lines[wrapped->count - 1] = current;
      }

      p++;
      continue;
    }

    // Find the next word
    const char *word = p;

    while (*p && *p != ' ' && *p != '\t' && *p != '\n') {
      p += utf8_char_length(p);
    }

    size_t word_length = (size_t)(p - word);
    char *candidate = malloc(word_length + strlen(
      wrapped->lines[wrapped->count - 1]
    ) + 2);

    if (!candidate) {
      wrap_free(wrapped);
      return false;
    }

    char *current = wrapped->lines[wrapped->count - 1];
    bool has_content = current[0] != '\0';

    snprintf(
        candidate,
        word_length + strlen(current) + 2,
        "%s%.*s",
        current,
        (int)word_length,
        word
    );

    // Move the whole word to a new line if it fits there
    if (has_content &&
      MeasureTextEx(f, candidate, size, spacing).x > max_w) {
      /* Remove trailing whitespace before starting a new line. */
      while (*current) {
        size_t length = strlen(current);

        if (current[length - 1] != ' ' &&
          current[length - 1] != '\t') {
          break;
        }

        current[length - 1] = '\0';
      }

      if (!wrap_add_line(wrapped)) {
        free(candidate);
        wrap_free(wrapped);
        return false;
      }

      current = wrapped->lines[wrapped->count - 1];
      has_content = false;
    }

    free(candidate);
    // Append the word character by character
    // This also handles words wider than the available box
    while (word_length > 0) {
      size_t char_length = utf8_char_length(word);

      if (char_length > word_length) {
        char_length = 1;
      }

      current = wrapped->lines[wrapped->count - 1];
      size_t current_length = strlen(current);

      char *test = malloc(current_length + char_length + 2);

      if (!test) {
        wrap_free(wrapped);
        return false;
      }

      snprintf(
        test,
        current_length + char_length + 2,
        "%s%.*s",
        current,
        (int)char_length,
        word
      );

      bool too_wide =
        MeasureTextEx(f, test, size, spacing).x > max_w;

      free(test);

      if (too_wide && current_length > 0) {
        if (!wrap_add_line(wrapped)) {
          wrap_free(wrapped);
          return false;
        }

        current = wrapped->lines[wrapped->count - 1];
      }

      if (!wrap_append(&current, word, char_length)) {
        wrap_free(wrapped);
        return false;
      }

      wrapped->lines[wrapped->count - 1] = current;

      word += char_length;
      word_length -= char_length;
    }
  }

  return true;
}

void ui_text_wrapped(Font f, float size, const char *s, Rectangle box, Color c) {
  if (!s || s[0] == '\0' || box.width <= 0 || box.height <= 0) {
    return;
  }

  float spacing = size * 0.04f;
  WrappedText wrapped = { 0 };

  if (!wrap_split_lines(f, size, spacing, s, box.width, &wrapped)) {
    return;
  }

  float line_h = size * 1.25f;
  float total_h = (float)wrapped.count * line_h;
  float start_y = box.y + (box.height - total_h) * 0.5f;

  if (start_y < box.y) {
    start_y = box.y;
  }

  BeginScissorMode(
    (int)box.x,
    (int)box.y,
    (int)box.width,
    (int)box.height
  );

  for (size_t i = 0; i < wrapped.count; i++) {
    Vector2 m = MeasureTextEx(f, wrapped.lines[i], size, spacing);

    Vector2 pos = {
      box.x + (box.width - m.x) * 0.5f,
      start_y + (float)i * line_h
    };

    DrawTextEx(f, wrapped.lines[i], pos, size, spacing, c);
  }

  EndScissorMode();

  wrap_free(&wrapped);
}
