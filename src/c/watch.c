// Helvetica Standard: a plain analogue watchface in the style of a station clock.
// Everything is drawn from the screen size, so the same code runs on round and
// rectangular Pebbles. Fonts: HS Heros (a subset of TeX Gyre Heros, a free font
// with the shapes of Helvetica).
#include <pebble.h>

#if PBL_DISPLAY_WIDTH >= 260
  #define RES_LOGO RESOURCE_ID_FONT_LOGO_15
  #define RES_SUB  RESOURCE_ID_FONT_SUB_11
  #define RES_DATE RESOURCE_ID_FONT_DATE_13
  #define LOGO_PX 15
  #define SUB_PX 11
  #define DATE_PX 13
#elif PBL_DISPLAY_WIDTH >= 180
  #define RES_LOGO RESOURCE_ID_FONT_LOGO_13
  #define RES_SUB  RESOURCE_ID_FONT_SUB_10
  #define RES_DATE RESOURCE_ID_FONT_DATE_12
  #define LOGO_PX 13
  #define SUB_PX 10
  #define DATE_PX 12
#else
  #define RES_LOGO RESOURCE_ID_FONT_LOGO_11
  #define RES_SUB  RESOURCE_ID_FONT_SUB_9
  #define RES_DATE RESOURCE_ID_FONT_DATE_11
  #define LOGO_PX 11
  #define SUB_PX 9
  #define DATE_PX 11
#endif

#define COL_FACE  GColorWhite
#define COL_INK   GColorBlack
#define COL_RED   PBL_IF_COLOR_ELSE(GColorRed, GColorBlack)

static Window *s_window;
static Layer *s_face_layer, *s_hands_layer;
static GFont s_font_logo, s_font_sub, s_font_date;
static GPoint s_center;
static int s_radius;
static int s_battery = 100;
static bool s_charging = false;
static bool s_connected = true;

static const char *const WEEKDAY[7] = {"SUN", "MON", "TUE", "WED", "THU", "FRI", "SAT"};

// A point at `dist` from the centre in direction `angle` (0 = 12 o'clock).
static GPoint polar(int32_t angle, int dist) {
  return GPoint(s_center.x + sin_lookup(angle) * dist / TRIG_MAX_RATIO,
                s_center.y - cos_lookup(angle) * dist / TRIG_MAX_RATIO);
}

// Offsets along and across a direction, for drawing bars with square ends.
static GPoint along(int32_t angle, int dist, int side) {
  int32_t s = sin_lookup(angle), c = cos_lookup(angle);
  return GPoint(s_center.x + (s * dist + c * side) / TRIG_MAX_RATIO,
                s_center.y + (-c * dist + s * side) / TRIG_MAX_RATIO);
}

// Fill a polygon given as (distance, half width) pairs along `angle`.
static void fill_shape(GContext *ctx, int32_t angle, const int16_t (*pts)[2], int n) {
  GPoint p[8];
  for (int i = 0; i < n; i++) {
    p[i] = along(angle, pts[i][0], pts[i][1]);
  }
  GPath path = { .num_points = n, .points = p, .rotation = 0, .offset = GPointZero };
  gpath_draw_filled(ctx, &path);
}

static void bar(GContext *ctx, int32_t angle, int from, int to, int half_from, int half_to) {
  const int16_t pts[4][2] = {
    {from, -half_from}, {to, -half_to}, {to, half_to}, {from, half_from},
  };
  fill_shape(ctx, angle, pts, 4);
}

static GSize text_size(const char *text, GFont font) {
  return graphics_text_layout_get_content_size(text, font, GRect(0, 0, 200, 60),
                                               GTextOverflowModeFill, GTextAlignmentLeft);
}

// Draw `text` centred on `cx`, one letter at a time with `tracking` pixels between letters.
static void draw_tracked(GContext *ctx, const char *text, GFont font, int cx, int y, int tracking) {
  char ch[2] = {0, 0};
  int total = 0, n = strlen(text);
  for (int i = 0; i < n; i++) {
    ch[0] = text[i];
    total += text_size(ch, font).w + (i < n - 1 ? tracking : 0);
  }
  int x = cx - total / 2;
  for (int i = 0; i < n; i++) {
    ch[0] = text[i];
    int w = text_size(ch, font).w;
    graphics_draw_text(ctx, ch, font, GRect(x, y, w + 4, 40), GTextOverflowModeFill, GTextAlignmentLeft, NULL);
    x += w + tracking;
  }
}

static void face_update_proc(Layer *layer, GContext *ctx) {
  GRect b = layer_get_bounds(layer);
  int r = s_radius;
  graphics_context_set_fill_color(ctx, COL_FACE);
  graphics_fill_rect(ctx, b, 0, GCornerNone);

  // 60 ticks: thick bars for the hours, thin bars for the minutes
  graphics_context_set_fill_color(ctx, COL_INK);
  graphics_context_set_stroke_color(ctx, COL_INK);
  int outer = r - r * 3 / 100;
  for (int m = 0; m < 60; m++) {
    int32_t a = TRIG_MAX_ANGLE * m / 60;
    if (m % 5 == 0) {
      int half = r * 35 / 1000 + 1;
      bar(ctx, a, outer - r * 22 / 100, outer, half, half);
    } else {
      int half = r >= 100 ? 1 : 0;
      if (half) {
        bar(ctx, a, outer - r * 7 / 100, outer, half, half);
      } else {
        graphics_draw_line(ctx, polar(a, outer - r * 7 / 100), polar(a, outer));
      }
    }
  }

  // Name under 12 o'clock: "HELVETICA" with wide letter spacing, and below it a
  // small Japanese flag (red frame, red disc) followed by "Standard".
  graphics_context_set_text_color(ctx, COL_INK);
  draw_tracked(ctx, "HELVETICA", s_font_logo, s_center.x, s_center.y - r * 46 / 100 - LOGO_PX / 4,
               LOGO_PX * 15 / 100 + 1);

  int sub_y = s_center.y - r * 28 / 100;
  int fh = SUB_PX * 7 / 10 + 1;
  int fw = fh * 3 / 2;
  GSize sub = text_size("Standard", s_font_sub);
  int gap = SUB_PX / 3 + 1;
  int x0 = s_center.x - (fw + gap + sub.w) / 2;
  GRect flag = GRect(x0, sub_y, fw, fh);
  graphics_context_set_fill_color(ctx, GColorWhite);
  graphics_fill_rect(ctx, flag, 0, GCornerNone);
  graphics_context_set_stroke_color(ctx, COL_RED);
  graphics_draw_rect(ctx, flag);
  graphics_context_set_fill_color(ctx, COL_RED);
  graphics_fill_circle(ctx, GPoint(flag.origin.x + fw / 2, flag.origin.y + fh / 2), fh * 3 / 10);
  graphics_draw_text(ctx, "Standard", s_font_sub,
                     GRect(x0 + fw + gap, sub_y + fh / 2 - SUB_PX * 7 / 10, sub.w + 4, SUB_PX + 6),
                     GTextOverflowModeFill, GTextAlignmentLeft, NULL);

  // Day-date window at 3 o'clock: "SAT | 31"
  time_t now = time(NULL);
  struct tm *t = localtime(&now);
  char mday[4];
  snprintf(mday, sizeof(mday), "%d", t->tm_mday);
  int wh = DATE_PX + DATE_PX / 2;
  int day_w = text_size("WED", s_font_date).w + DATE_PX / 2 + 2;
  int num_w = text_size("30", s_font_date).w + DATE_PX / 2 + 2;
  int wx = s_center.x + r * 70 / 100 - day_w - num_w;
  GRect win = GRect(wx, s_center.y - wh / 2, day_w + num_w, wh);
  graphics_context_set_fill_color(ctx, GColorWhite);
  graphics_fill_rect(ctx, win, 0, GCornerNone);
  graphics_context_set_stroke_color(ctx, COL_INK);
  graphics_context_set_stroke_width(ctx, 1);
  graphics_draw_rect(ctx, win);
  graphics_draw_rect(ctx, grect_inset(win, GEdgeInsets(1)));
  graphics_draw_line(ctx, GPoint(wx + day_w, win.origin.y), GPoint(wx + day_w, win.origin.y + wh - 1));
  int ty = s_center.y - DATE_PX * 3 / 4 + 1;
  graphics_context_set_text_color(ctx, COL_INK);
  graphics_draw_text(ctx, WEEKDAY[t->tm_wday], s_font_date, GRect(wx, ty, day_w, wh),
                     GTextOverflowModeFill, GTextAlignmentCenter, NULL);
  graphics_draw_text(ctx, mday, s_font_date, GRect(wx + day_w, ty, num_w, wh),
                     GTextOverflowModeFill, GTextAlignmentCenter, NULL);

  int line_h = DATE_PX + 6;
  // Shown only when needed: a small red battery at 20% or less, and "NO BT"
  // while the phone is disconnected.
  int by = s_center.y + r * 50 / 100;
  if (s_battery <= 20 && !s_charging) {
    int bw = r * 12 / 100 + 4, bh = r * 6 / 100 + 3;
    GRect cell = GRect(s_center.x - bw / 2 - 1, by, bw, bh);
    graphics_context_set_stroke_color(ctx, COL_RED);
    graphics_draw_rect(ctx, cell);
    graphics_context_set_fill_color(ctx, COL_RED);
    graphics_fill_rect(ctx, GRect(cell.origin.x + bw, by + bh / 4, 2, bh - bh / 2), 0, GCornerNone);
    int fill = (bw - 4) * s_battery / 100;
    graphics_fill_rect(ctx, GRect(cell.origin.x + 2, by + 2, fill < 1 ? 1 : fill, bh - 4), 0, GCornerNone);
    by += bh + 2;
  }
  if (!s_connected) {
    graphics_context_set_text_color(ctx, COL_RED);
    graphics_draw_text(ctx, "NO BT", s_font_date, GRect(s_center.x - r, by - line_h / 4, 2 * r, line_h),
                       GTextOverflowModeFill, GTextAlignmentCenter, NULL);
  }
}

static void hands_update_proc(Layer *layer, GContext *ctx) {
  time_t now = time(NULL);
  struct tm *t = localtime(&now);
  int r = s_radius;

  int32_t a_hour = TRIG_MAX_ANGLE * ((t->tm_hour % 12) * 60 + t->tm_min) / 720;
  int32_t a_min = TRIG_MAX_ANGLE * (t->tm_min * 60 + t->tm_sec) / 3600;
  int32_t a_sec = TRIG_MAX_ANGLE * t->tm_sec / 60;

  graphics_context_set_fill_color(ctx, COL_INK);
  bar(ctx, a_hour, -r * 20 / 100, r * 62 / 100, r * 58 / 1000 + 1, r * 44 / 1000 + 1);
  // The minute hand has a white edge, so it stays visible where it crosses the hour hand.
  int edge = r >= 100 ? 2 : 1;
  graphics_context_set_fill_color(ctx, COL_FACE);
  bar(ctx, a_min, -r * 20 / 100 - edge, r * 92 / 100 + edge,
      r * 35 / 1000 + 1 + edge, r * 24 / 1000 + 1 + edge);
  graphics_context_set_fill_color(ctx, COL_INK);
  bar(ctx, a_min, -r * 20 / 100, r * 92 / 100, r * 35 / 1000 + 1, r * 24 / 1000 + 1);

  // second hand: a thin red needle with a red arrow head
  graphics_context_set_fill_color(ctx, COL_RED);
  int shaft = r * 12 / 1000 + 1;
  int head = r * 45 / 1000 + 1;
  int base = r * 74 / 100, tip = r * 88 / 100;
  const int16_t sec[7][2] = {
    {-r * 28 / 100, -shaft}, {base, -shaft}, {base, -head},
    {tip, 0},
    {base, head}, {base, shaft}, {-r * 28 / 100, shaft},
  };
  fill_shape(ctx, a_sec, sec, 7);
  graphics_fill_circle(ctx, s_center, r * 3 / 100 + 1);
}

static void tick_handler(struct tm *tick_time, TimeUnits units_changed) {
  if (units_changed & DAY_UNIT) {
    layer_mark_dirty(s_face_layer);
  }
  layer_mark_dirty(s_hands_layer);
}

static void battery_handler(BatteryChargeState state) {
  s_battery = state.charge_percent;
  s_charging = state.is_charging;
  if (s_face_layer) layer_mark_dirty(s_face_layer);
}

static void connection_handler(bool connected) {
  if (s_connected && !connected) {
    static const uint32_t segments[] = {400, 200, 400, 200, 400};
    VibePattern pat = { .durations = segments, .num_segments = ARRAY_LENGTH(segments) };
    vibes_enqueue_custom_pattern(pat);
  }
  s_connected = connected;
  if (s_face_layer) layer_mark_dirty(s_face_layer);
}

static void window_load(Window *window) {
  Layer *root = window_get_root_layer(window);
  GRect b = layer_get_bounds(root);
  s_center = grect_center_point(&b);
  int side = b.size.w < b.size.h ? b.size.w : b.size.h;
  s_radius = side / 2 - PBL_IF_ROUND_ELSE(0, 2);

  s_font_logo = fonts_load_custom_font(resource_get_handle(RES_LOGO));
  s_font_sub  = fonts_load_custom_font(resource_get_handle(RES_SUB));
  s_font_date = fonts_load_custom_font(resource_get_handle(RES_DATE));

  s_face_layer = layer_create(b);
  layer_set_update_proc(s_face_layer, face_update_proc);
  layer_add_child(root, s_face_layer);
  s_hands_layer = layer_create(b);
  layer_set_update_proc(s_hands_layer, hands_update_proc);
  layer_add_child(root, s_hands_layer);
}

static void window_unload(Window *window) {
  layer_destroy(s_hands_layer);
  layer_destroy(s_face_layer);
  s_face_layer = s_hands_layer = NULL;
  fonts_unload_custom_font(s_font_logo);
  fonts_unload_custom_font(s_font_sub);
  fonts_unload_custom_font(s_font_date);
}

static void init(void) {
  s_window = window_create();
  window_set_window_handlers(s_window, (WindowHandlers) {
    .load = window_load,
    .unload = window_unload,
  });
  window_stack_push(s_window, true);

  battery_handler(battery_state_service_peek());
  s_connected = connection_service_peek_pebble_app_connection();
  tick_timer_service_subscribe(SECOND_UNIT, tick_handler);
  battery_state_service_subscribe(battery_handler);
  connection_service_subscribe((ConnectionHandlers) { .pebble_app_connection_handler = connection_handler });
}

static void deinit(void) {
  tick_timer_service_unsubscribe();
  battery_state_service_unsubscribe();
  connection_service_unsubscribe();
  window_destroy(s_window);
}

int main(void) {
  init();
  app_event_loop();
  deinit();
}
