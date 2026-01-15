typedef struct Vec2 Vec2;
struct Vec2 {
  float x;
  float y;
};

typedef struct Vec3 Vec3;
struct Vec3 {
  float x;
  float y;
  float z;
};

typedef struct Vertex Vertex;
struct Vertex {
  Vec3 color;
  Vec2 pos;
};
