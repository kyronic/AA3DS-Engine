# 1. Compiler Settings
CXX = clang++
CXXFLAGS = -std=c++17 -Wall -O3 -g -I./ -I./SDL2 -I./SDL2_image -I./SDL2_mixer -I./SDL2_ttf -I./lua -I./LuaBridge -I./box2d/include -I./box2d/src

LDLIBS = -lSDL2 -lSDL2_image -lSDL2_mixer -lSDL2_ttf

# 2. Project Files
LUA_SRCS = $(wildcard lua/*.c)
# --- NEW: Recursively find all Box2D .cpp files ---
BOX2D_SRCS = $(shell find box2d -name '*.cpp') 
# --- UPDATED: Add $(BOX2D_SRCS) to the end of your SRCS list ---
SRCS = main.cpp SceneDB.cpp TextDB.cpp Input.cpp Actor.cpp ComponentDB.cpp ImageDB.cpp AudioDB.cpp Camera.cpp Rigidbody.cpp PhysicsListener.cpp Physics.cpp EventBus.cpp ParticleSystem.cpp $(LUA_SRCS) $(BOX2D_SRCS)
OBJS = $(SRCS:.cpp=.o)
OBJS_FINAL = $(OBJS:.c=.o)

# 3. Output Name
TARGET = game_engine_linux

# 4. Build Rules
all: $(TARGET)

# --- THE DEBUG MAGIC ---
# 1. Override CXXFLAGS to drop -O3 and use -O0 instead
debug: CXXFLAGS = -std=c++17 -Wall -O0 -g -I./ -I./SDL2 -I./SDL2_image -I./SDL2_mixer -I./SDL2_ttf -I./lua -I./LuaBridge -I./box2d/include -I./box2d/src
# 2. Force a clean, then build the target with the new flags
debug: clean $(TARGET)
# -----------------------

$(TARGET): $(OBJS_FINAL)
	$(CXX) $(CXXFLAGS) -o $(TARGET) $(OBJS_FINAL) $(LDLIBS)

# Compile C++ files
%.o: %.cpp
	$(CXX) $(CXXFLAGS) -c $< -o $@

# Compile standard C files (for Lua)
%.o: %.c
	clang -O2 -Wall -c $< -o $@

clean:
	rm -f $(OBJS_FINAL) $(TARGET)