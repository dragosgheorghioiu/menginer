#ifndef WINDOW_MENG_
#define WINDOW_MENG_

enum WINDOW_API_TYPE { GLFW };

typedef struct MainWindow MainWindow;
struct MainWindow {
  void *window;

  u32 width;
  u32 height;
  enum WINDOW_API_TYPE type;
};

typedef struct BufferSize BufferSize;
struct BufferSize {
  u32 width;
  u32 height;
};

// NOTE: maybe should include windows resize event
global_variable b32 windowShouldClose = 0;

global_variable MainWindow mainWindow;

void setup_window(void);
void cleanup_window(void);

BufferSize query_window_framebuffer_size(void);
void wait_for_window_events(void);

void process_input(void);

void close_window(void);



#endif // WINDOW_MENG_
