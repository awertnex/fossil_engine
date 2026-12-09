-include ../../Makefile.prefix

SRC = main.c \
	  chunking/chunk_draw.c \
	  chunking/chunk_work.c \
	  chunking/chunking.c \
	  gui/gui.c \
	  gui/gui_callbacks.c \
	  gui/gui_menus.c \
	  plugins/chunking_debug_tools/chunk_gizmo.c \
	  plugins/chunking_debug_tools/chunking_debug_tools.c \
	  plugins/super_debugger/super_debugger.c \
	  plugins/super_debugger/super_debugger_callbacks.c \
	  settings/settings.c \
	  terrain/biome.c \
	  terrain/terrain.c \
	  assets.c \
	  common.c \
	  dir.c \
	  input.c \
	  player.c \
	  world.c

OBJ = $(patsubst %.c,$(DIR_OBJ)/%.o,$(SRC))

all: link package

$(DIR_OBJ)/%.o: $(DIR_SRC)/%.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) $(DEP_CFLAGS) -MF $(@:.o=.d) -c $< -o $@

-include $(OBJ:.o=.d)

link: $(OBJ)
	@mkdir -p $(DIR_OUT)
	$(CC) $(LDFLAGS) $(DEP_LDFLAGS) $^ -o $(DIR_OUT)/hhc $(LDLIBS) $(DEP_LDLIBS)

package: link
	@cp -rp	../../fossil/fossil/* $(DIR_OUT)/
	@cp -rp	assets/ $(DIR_OUT)/
