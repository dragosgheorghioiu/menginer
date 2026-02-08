#ifndef WINDOW_MENG_
#define WINDOW_MENG_

enum WindowApiType { GLFW };

typedef struct MainWindow MainWindow;
struct MainWindow {
  void *window;

  u32 width;
  u32 height;
  enum WindowApiType type;
};

typedef struct BufferSize BufferSize;
struct BufferSize {
  u32 width;
  u32 height;
};

// NOTE: maybe should include windows resize event
global_variable b32 windowShouldClose = 0;
global_variable b32 hiddenCursor = 0;

global_variable MainWindow mainWindow;

internal void setup_window(void);
internal void cleanup_window(void);

internal BufferSize query_window_framebuffer_size(void);
internal void wait_for_window_events(void);

internal void toggle_hidden_cursor(void);
internal void hide_cursor(void);
internal void show_cursor(void);

internal void close_window(void);
#endif // WINDOW_MENG_
