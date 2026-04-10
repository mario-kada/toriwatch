#include <pebble.h>

static Window *s_main_window;
static TextLayer *s_time_layer;
static GBitmap *s_bitmap;
static BitmapLayer *s_bitmap_layer;
#if defined(PBL_HEALTH)
static GBitmap *s_steps_bitmap;
static BitmapLayer *s_steps_bitmap_layer;
static TextLayer *s_steps_text_layer;

static GBitmap *s_heart_bitmap;
static BitmapLayer *s_heart_bitmap_layer;
static TextLayer *s_heart_text_layer;
#endif



static void update_time() {
  // Get a tm structure
  time_t temp = time(NULL); 
  struct tm *tick_time = localtime(&temp);

  // Write the current hours and minutes into a buffer
  static char s_buffer[8];
  strftime(s_buffer, sizeof(s_buffer), clock_is_24h_style() ?
                                          "%H:%M" : "%I:%M", tick_time);


  // Display this time on the TextLayer
  text_layer_set_text(s_time_layer, s_buffer);
}

#if defined(PBL_HEALTH)
static void health_update() {
  time_t now = time(NULL);
  time_t start = time_start_of_today();

  // Get the current step count
  HealthMetric steps_metric = HealthMetricStepCount;

  HealthServiceAccessibilityMask steps_mask = health_service_metric_accessible(steps_metric, start, now);
  if (steps_mask & HealthServiceAccessibilityMaskAvailable)
  {
    int steps = health_service_sum_today(steps_metric);
    static char s_steps_buffer[8];
    snprintf(s_steps_buffer, sizeof(s_steps_buffer), "%d", steps);
    text_layer_set_text(s_steps_text_layer, s_steps_buffer);
  } else {
    layer_set_hidden(bitmap_layer_get_layer(s_steps_bitmap_layer), true);
    layer_set_hidden(text_layer_get_layer(s_steps_text_layer), true);
  }

  // Get the current heart rate
  HealthMetric heart_metric = HealthMetricHeartRateBPM;
  HealthServiceAccessibilityMask heart_mask = health_service_metric_accessible(heart_metric, start, now);
  if (heart_mask & HealthServiceAccessibilityMaskAvailable)
  {
    int heart_rate = health_service_sum_today(heart_metric);
    if (heart_rate == 0) {
      layer_set_hidden(bitmap_layer_get_layer(s_heart_bitmap_layer), true);
      layer_set_hidden(text_layer_get_layer(s_heart_text_layer), true);
      return;
    }
    static char s_heart_buffer[8];
    snprintf(s_heart_buffer, sizeof(s_heart_buffer), "%d", heart_rate);
    text_layer_set_text(s_heart_text_layer, s_heart_buffer);
  } else {
    layer_set_hidden(bitmap_layer_get_layer(s_heart_bitmap_layer), true);
    layer_set_hidden(text_layer_get_layer(s_heart_text_layer), true);
  }
}

static void health_handler(HealthEventType event, void *context)
{
    if (event == HealthEventSignificantUpdate || event == HealthEventMovementUpdate || event == HealthEventHeartRateUpdate)
    {
        health_update();
    }
}
#endif

static void tick_handler(struct tm *tick_time, TimeUnits units_changed) {
  update_time();
}

static void main_window_load(Window *window) {
  // Get information about the Window
  Layer *window_layer = window_get_root_layer(window);
  GRect bounds = layer_get_bounds(window_layer);
  APP_LOG(APP_LOG_LEVEL_ERROR, "Window bounds: x=%d, y=%d, w=%d, h=%d", bounds.origin.x, bounds.origin.y, bounds.size.w, bounds.size.h);

  // Create the TextLayer with specific bounds
  s_time_layer = text_layer_create(
      GRect(PBL_IF_ROUND_ELSE(32, 28), PBL_IF_ROUND_ELSE(65, 60), bounds.size.w, 60));
  
  // Improve the layout to be more like a watchface
  text_layer_set_background_color(s_time_layer, GColorClear);
  text_layer_set_text_color(s_time_layer, GColorWhite);
  text_layer_set_text(s_time_layer, "00:00");
  text_layer_set_font(s_time_layer, fonts_get_system_font(PBL_IF_ROUND_ELSE(FONT_KEY_LECO_32_BOLD_NUMBERS, FONT_KEY_LECO_26_BOLD_NUMBERS_AM_PM)));
  text_layer_set_text_alignment(s_time_layer, GTextAlignmentCenter);
  

  
  // Add to Window 
  s_bitmap = gbitmap_create_with_resource(PBL_IF_ROUND_ELSE(RESOURCE_ID_TORI, RESOURCE_ID_TORIS));
  s_bitmap_layer = bitmap_layer_create(bounds);
#ifdef PBL_COLOR
  bitmap_layer_set_background_color(s_bitmap_layer, GColorTiffanyBlue);
#else
  bitmap_layer_set_background_color(s_bitmap_layer, GColorLightGray);
#endif
  bitmap_layer_set_bitmap(s_bitmap_layer, s_bitmap);
  bitmap_layer_set_compositing_mode(s_bitmap_layer, GCompOpSet);
  layer_add_child(window_layer, bitmap_layer_get_layer(s_bitmap_layer));
  
#if defined(PBL_HEALTH)
  // Create Layer to contain steps bitmap and text
  GRect steps_rect = GRect(PBL_IF_ROUND_ELSE(45, 30), bounds.size.h - PBL_IF_ROUND_ELSE(35, 30), bounds.size.w, bounds.size.h);

  // Create the BitmapLayer for steps
  s_steps_bitmap = gbitmap_create_with_resource(RESOURCE_ID_FOOT);
  GRect steps_bitmap_bounds = gbitmap_get_bounds(s_steps_bitmap);
  s_steps_bitmap_layer = bitmap_layer_create(
      GRect(steps_rect.origin.x, steps_rect.origin.y + 5, steps_bitmap_bounds.size.w, steps_bitmap_bounds.size.h));
  bitmap_layer_set_compositing_mode(s_steps_bitmap_layer, GCompOpSet);
  bitmap_layer_set_bitmap(s_steps_bitmap_layer, s_steps_bitmap);
  layer_add_child(window_layer, bitmap_layer_get_layer(s_steps_bitmap_layer));

  // Create the TextLayer for steps
  s_steps_text_layer = text_layer_create(
      GRect(steps_rect.origin.x + steps_bitmap_bounds.size.w + 5, steps_rect.origin.y, steps_rect.size.w, steps_rect.size.h));
  text_layer_set_background_color(s_steps_text_layer, GColorClear);
  text_layer_set_text_color(s_steps_text_layer, GColorWhite);
  text_layer_set_text(s_steps_text_layer, "0");
  text_layer_set_font(s_steps_text_layer, fonts_get_system_font(FONT_KEY_LECO_20_BOLD_NUMBERS));
  text_layer_set_text_alignment(s_steps_text_layer, GTextAlignmentLeft);
  layer_add_child(window_layer, text_layer_get_layer(s_steps_text_layer));

  // Create the TextLayer for heart rate
  GRect heart_rect = GRect(PBL_IF_ROUND_ELSE(60, 45), PBL_IF_ROUND_ELSE(20, 5), bounds.size.w, bounds.size.h);

  // Create the BitmapLayer for heart rate
  s_heart_bitmap = gbitmap_create_with_resource(RESOURCE_ID_HEART);
  GRect heart_bitmap_bounds = gbitmap_get_bounds(s_heart_bitmap);
  s_heart_bitmap_layer = bitmap_layer_create(
      GRect(heart_rect.origin.x, heart_rect.origin.y + 3, heart_bitmap_bounds.size.w, heart_bitmap_bounds.size.h));
  bitmap_layer_set_compositing_mode(s_heart_bitmap_layer, GCompOpSet);
  bitmap_layer_set_bitmap(s_heart_bitmap_layer, s_heart_bitmap);
  layer_add_child(window_layer, bitmap_layer_get_layer(s_heart_bitmap_layer));

  // Create the TextLayer for heart rate
  s_heart_text_layer = text_layer_create(
      GRect(heart_rect.origin.x + heart_bitmap_bounds.size.w + 5, heart_rect.origin.y, heart_rect.size.w, heart_rect.size.h));
  text_layer_set_background_color(s_heart_text_layer, GColorClear);
  text_layer_set_text_color(s_heart_text_layer, GColorWhite);
  text_layer_set_text(s_heart_text_layer, "0");
  text_layer_set_font(s_heart_text_layer, fonts_get_system_font(FONT_KEY_LECO_20_BOLD_NUMBERS));
  text_layer_set_text_alignment(s_heart_text_layer, GTextAlignmentLeft);
  layer_add_child(window_layer, text_layer_get_layer(s_heart_text_layer));
#endif


  // Add it as a child layer to the Window's root layer
  layer_add_child(window_layer, text_layer_get_layer(s_time_layer));

}



static void main_window_unload(Window *window) {
  // Destroy TextLayer
  text_layer_destroy(s_time_layer);
#if defined(PBL_HEALTH)
  text_layer_destroy(s_steps_text_layer);
  bitmap_layer_destroy(s_steps_bitmap_layer);
  gbitmap_destroy(s_steps_bitmap);

  text_layer_destroy(s_heart_text_layer);
  bitmap_layer_destroy(s_heart_bitmap_layer);
  gbitmap_destroy(s_heart_bitmap);
#endif
  bitmap_layer_destroy(s_bitmap_layer);
}


static void init() {
  // Create main Window element and assign to pointer
  s_main_window = window_create();

  // Set handlers to manage the elements inside the Window
  window_set_window_handlers(s_main_window, (WindowHandlers) {
    .load = main_window_load,
    .unload = main_window_unload
  });

  // Show the Window on the watch, with animated=true
  window_stack_push(s_main_window, true);

  // Make sure the time is displayed from the start
  update_time();

  // Register with TickTimerService
  tick_timer_service_subscribe(MINUTE_UNIT, tick_handler);

#if defined(PBL_HEALTH)
  // Initial health update
  health_update();

  // Subscribe to health events
  health_service_events_subscribe(health_handler, NULL);
#endif
}

static void deinit() {
  // Destroy Window
  window_destroy(s_main_window);
}

int main(void) {
  init();
  app_event_loop();
  deinit();
}