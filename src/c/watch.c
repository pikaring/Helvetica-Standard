// Helvetica Standard: a plain analogue watchface in the style of a station clock.
// Everything is drawn from the screen size, so the same code runs on round and
// rectangular Pebbles. Fonts: HS Heros (a subset of TeX Gyre Heros, a free font
// with the shapes of Helvetica).
#include <pebble.h>

#if PBL_DISPLAY_WIDTH >= 260
  #define RES_LOGO RESOURCE_ID_FONT_LOGO_28
  #define RES_SUB  RESOURCE_ID_FONT_SUB_13
  #define RES_DATE RESOURCE_ID_FONT_DATE_18
#elif PBL_DISPLAY_WIDTH >= 180
  #define RES_LOGO RESOURCE_ID_FONT_LOGO_22
  #define RES_SUB  RESOURCE_ID_FONT_SUB_11
  #define RES_DATE RESOURCE_ID_FONT_DATE_16
#else
  #define RES_LOGO RESOURCE_ID_FONT_LOGO_18
  #define RES_SUB  RESOURCE_ID_FONT_SUB_10
  #define RES_DATE RESOURCE_ID_FONT_DATE_14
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
static const char *const MONTH[12] = {"JAN", "FEB", "MAR", "APR", "MAY", "JUN",
                                      "JUL", "AUG", "SEP", "OCT", "NOV", "DEC"};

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

  // logo: "Helvetica" and a red label below it
  int logo_h = r * 26 / 100;
  int logo_y = s_center.y - r * 52 / 100;
  graphics_context_set_text_color(ctx, COL_INK);
  graphics_draw_text(ctx, "Helvetica", s_font_logo,
                     GRect(s_center.x - r, logo_y - logo_h / 4, 2 * r, logo_h + 4),
                     GTextOverflowModeFill, GTextAlignmentCenter, NULL);
  GSize logo = graphics_text_layout_get_content_size("Helvetica", s_font_logo,
                     GRect(0, 0, 2 * r, logo_h + 4), GTextOverflowModeFill, GTextAlignmentCenter);
  int label_h = r * 13 / 100 + 2;
  int label_y = logo_y + logo_h - logo_h / 4 + 1;
  GRect label = GRect(s_center.x - logo.w / 2, label_y, logo.w, label_h);
  graphics_context_set_fill_color(ctx, COL_RED);
  graphics_fill_rect(ctx, label, 0, GCornerNone);
  graphics_context_set_text_color(ctx, GColorWhite);
  graphics_draw_text(ctx, "STANDARD", s_font_sub,
                     GRect(label.origin.x, label.origin.y, label.size.w, label_h + 6),
                     GTextOverflowModeFill, GTextAlignmentCenter, NULL);

  // date
  time_t now = time(NULL);
  struct tm *t = localtime(&now);
  char date[16];
  snprintf(date, sizeof(date), "%s %d %s", WEEKDAY[t->tm_wday], t->tm_mday, MONTH[t->tm_mon]);
  int date_y = s_center.y + r * 26 / 100;
  graphics_context_set_text_color(ctx, COL_INK);
  graphics_draw_text(ctx, date, s_font_date, GRect(s_center.x - r, date_y, 2 * r, r * 22 / 100 + 4),
                     GTextOverflowModeFill, GTextAlignmentCenter, NULL);

  // battery: a small outlined cell; red when 20% or less
  int bw = r * 18 / 100, bh = r * 8 / 100 + 2;
  int by = s_center.y + r * 52 / 100;
  GRect cell = GRect(s_center.x - bw / 2 - 1, by, bw, bh);
  graphics_context_set_stroke_color(ctx, COL_INK);
  graphics_draw_rect(ctx, cell);
  graphics_context_set_fill_color(ctx, COL_INK);
  graphics_fill_rect(ctx, GRect(cell.origin.x + bw, by + bh / 4, 2, bh - bh / 2), 0, GCornerNone);
  int fill = (bw - 4) * s_battery / 100;
  if (fill < 1) fill = 1;
  graphics_context_set_fill_color(ctx, (s_battery <= 20 && !s_charging) ? COL_RED : COL_INK);
  graphics_fill_rect(ctx, GRect(cell.origin.x + 2, by + 2, fill, bh - 4), 0, GCornerNone);

  // shown only while the phone is disconnected
  if (!s_connected) {
    graphics_context_set_text_color(ctx, COL_RED);
    graphics_draw_text(ctx, "NO BT", s_font_date, GRect(s_center.x - r, by + bh, 2 * r, r * 22 / 100 + 4),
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
  bar(ctx, a_hour, -r * 20 / 100, r * 60 / 100, r * 5 / 100 + 1, r * 35 / 1000 + 1);
  bar(ctx, a_min, -r * 20 / 100, r * 90 / 100, r * 45 / 1000 + 1, r * 28 / 1000 + 1);

  // second hand: a thin red needle with an arrow head
  graphics_context_set_fill_color(ctx, COL_RED);
  int shaft = r * 15 / 1000 + 1;
  int head = r * 6 / 100 + 1;
  const int16_t sec[7][2] = {
    {-r * 25 / 100, -shaft}, {r * 66 / 100, -shaft}, {r * 66 / 100, -head},
    {r * 80 / 100, 0},
    {r * 66 / 100, head}, {r * 66 / 100, shaft}, {-r * 25 / 100, shaft},
  };
  fill_shape(ctx, a_sec, sec, 7);
  graphics_fill_circle(ctx, s_center, r * 5 / 100 + 1);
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
