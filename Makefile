CC = cc

NAME = fossil
FSL_ENGINE_VERSION_MAJOR = 0
FSL_ENGINE_VERSION_MINOR = 22
FSL_ENGINE_VERSION_PATCH = 0
FSL_ENGINE_VERSION_BUILD = -dev
FSL_ENGINE_VERSION = v$(FSL_ENGINE_VERSION_MAJOR).$(FSL_ENGINE_VERSION_MINOR).$(FSL_ENGINE_VERSION_PATCH)$(FSL_ENGINE_VERSION_BUILD)

DIR_OBJ = objects

ifeq ($(filter release,$(MAKECMDGOALS)),release)
	BUILD_TYPE = Release
	DIR_OBJ_BUILD = $(DIR_OBJ)/release
	CFLAGS += -Ofast \
			  -DFOSSIL_RELEASE_BUILD
else
	BUILD_TYPE = Debug
	DIR_OBJ_BUILD = $(DIR_OBJ)/debug
	CFLAGS += -Wall \
			  -Wextra \
			  -Wpedantic \
			  -Wformat-truncation=0 \
			  -ggdb
endif

UNAME_S =
UNAME_M =
ifneq ($(OS),Windows_NT)
	UNAME_S = $(shell uname -s)
endif

ifeq ($(OS),Windows_NT) # platform: Windows
	PLATFORM = windows
	PLATFORM_FULL = win64
	DIR_OUT = lib/$(PLATFORM)
	RPATH = %CD%

	LDFLAGS += -fdeclspec

	LDLIBS += -lgdi32 \
			  -lwinmm \
			  -mwindows
else ifeq ($(UNAME_S),Linux) # platform: Linux
	UNAME_M = $(shell uname -m)
	PLATFORM = linux
	PLATFORM_FULL = $(PLATFORM)_$(UNAME_M)
	DIR_OUT = lib/$(PLATFORM)
	RPATH = $$ORIGIN
else # unsupported platform
    $(error Unsupported platform)
endif # platform

OUT0 = lib$(NAME).so
OUT1 = lib$(NAME).so.$(FSL_ENGINE_VERSION_MAJOR)
OUT2 = lib$(NAME).so.$(FSL_ENGINE_VERSION_MAJOR).$(FSL_ENGINE_VERSION_MINOR).$(FSL_ENGINE_VERSION_PATCH)
ARCHIVE = fossil_engine-$(FSL_ENGINE_VERSION)-$(PLATFORM_FULL)

CFLAGS = -ffile-prefix-map=$(CURDIR)= \
		 -fPIC \
		 -fvisibility=hidden \
		 -std=c89 \
		 -D_GNU_SOURCE \
		 -DGLAD_API_CALL_EXPORT \
		 -DGLAD_API_CALL_EXPORT_BUILD \
		 -MMD \
		 -MP

LDFLAGS += -Llib/$(PLATFORM) \
		   -L$(DIR_OUT) \
		   -Wl,-rpath,'$(RPATH)' \
		   -shared

LDLIBS += -lm \
		  -lmvec \
		  -lglfw

SRC = src/external/glad/gl.c \
	  src/assets/assets.c \
	  src/assets/model.c \
	  src/assets/mesh/mesh.c \
	  src/assets/mesh/mesh_loader_fmesh.c \
	  src/assets/mesh/mesh_loader_gltf.c \
	  src/assets/mesh/mesh_loader_obj.c \
	  src/engine/engine.c \
	  src/engine/engine_assets.c \
	  src/engine/engine_deps_implementation.c \
	  src/file_io/file_io.c \
	  src/file_io/file_io_$(PLATFORM).c \
	  src/input/input.c \
	  src/input/input_key_codes.c \
	  src/logger/logger.c \
	  src/math/math.c \
	  src/math/perlin_noise.c \
	  src/memory/memory.c \
	  src/memory/memory_$(PLATFORM).c \
	  src/physics/collision.c \
	  src/physics/physics.c \
	  src/process/process_$(PLATFORM).c \
	  src/shaders/shaders.c \
	  src/shaders/shader_pre_processor.c \
	  src/string/string.c \
	  src/time/time.c \
	  src/time/time_$(PLATFORM).c \
	  src/ui/ui.c \
	  src/ui/ui_element.c \
	  src/ui/ui_event.c \
	  src/plugins/fsl_native/big_num_separator/big_num_separator.c \
	  src/plugins/fsl_native/torus_noise/torus_noise.c \
	  src/plugins/fsl_native/torus_noise/torus_sample.c

OBJ = $(patsubst src/%.c,$(DIR_OBJ_BUILD)/%.o,$(SRC))

.PHONY: all link release build-examples package archive-$(PLATFORM) clean

all: link package notify

$(DIR_OBJ_BUILD)/%.o: src/%.c
	mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -MF $(@:.o=.d) -c $< -o $@

-include $(OBJ:.o=.d)

link: $(OBJ)
	$(CC) $(LDFLAGS) $^ -o $(DIR_OUT)/$(OUT2) $(LDLIBS)

release: link package archive-$(PLATFORM) notify

build-examples: notify
	$(MAKE) -C examples/

package: link
	@ln -sf $(OUT2) $(DIR_OUT)/$(OUT1)
	@ln -sf $(OUT1) $(DIR_OUT)/$(OUT0)
	@mkdir -p \
		fossil/deps/fossil/assets/mesh/ \
		fossil/deps/fossil/common/ \
		fossil/deps/fossil/engine/ \
		fossil/deps/fossil/file_io/ \
		fossil/deps/fossil/input/ \
		fossil/deps/fossil/external/glad/ \
		fossil/deps/fossil/logger/ \
		fossil/deps/fossil/math/ \
		fossil/deps/fossil/memory/ \
		fossil/deps/fossil/physics/ \
		fossil/deps/fossil/process/ \
		fossil/deps/fossil/shaders/ \
		fossil/deps/fossil/string/ \
		fossil/deps/fossil/time/ \
		fossil/deps/fossil/ui/ \
		fossil/fossil/fossil/logs/ \
		fossil/deps/fossil/plugins/fsl_native/big_num_separator/ \
		fossil/deps/fossil/plugins/fsl_native/torus_noise/ \
		fossil/$(DIR_OUT)/
	@cp -p README.md						fossil/
	@cp -p LICENSE version.txt				fossil/deps/fossil/
	@cp -p LICENSE version.txt				fossil/fossil/fossil/
	@cp -rp assets/							fossil/fossil/fossil/
	@cp -rp $(DIR_OUT)/*					fossil/$(DIR_OUT)/
	@cp -rp $(DIR_OUT)/*					fossil/fossil/
	@cp -rp src/common/						fossil/deps/fossil/
	@cp -rp src/external/buildtool/			fossil/deps/fossil/external/
	@cp -p src/external/glfw3.h				fossil/deps/fossil/external/
	@cp -p src/external/glad/gl.h			fossil/deps/fossil/external/glad/
	@cp -p src/external/glad/khrplatform.h	fossil/deps/fossil/external/glad/
	@cp -p src/assets/asset_types.h			fossil/deps/fossil/assets/
	@cp -p src/assets/assets.h				fossil/deps/fossil/assets/
	@cp -p src/assets/mesh/mesh.h			fossil/deps/fossil/assets/mesh/
	@cp -p src/engine/engine.h				fossil/deps/fossil/engine/
	@cp -p src/engine/engine_assets.h		fossil/deps/fossil/engine/
	@cp -p src/file_io/file_io.h			fossil/deps/fossil/file_io/
	@cp -p src/input/input.h				fossil/deps/fossil/input/
	@cp -p src/input/input_key_codes.h		fossil/deps/fossil/input/
	@cp -p src/logger/logger.h				fossil/deps/fossil/logger/
	@cp -p src/math/math.h \
		src/math/matrix.h \
		src/math/noise.h \
		src/math/trigonometry.h \
		src/math/vector.h \
		fossil/deps/fossil/math/
	@cp -p src/memory/memory.h				fossil/deps/fossil/memory/
	@cp -p src/memory/memory_types.h		fossil/deps/fossil/memory/
	@cp -p src/physics/collision.h			fossil/deps/fossil/physics/
	@cp -p src/physics/transform.h			fossil/deps/fossil/physics/
	@cp -p src/physics/physics_types.h		fossil/deps/fossil/physics/
	@cp -p src/process/process.h			fossil/deps/fossil/process/
	@cp -p src/shaders/shader_types.h		fossil/deps/fossil/shaders/
	@cp -p src/shaders/shaders.h			fossil/deps/fossil/shaders/
	@cp -p src/string/string.h				fossil/deps/fossil/string/
	@cp -p src/time/time.h					fossil/deps/fossil/time/
	@cp -p src/ui/ui.h \
		src/ui/ui_config.h \
		src/ui/ui_element.h \
		src/ui/ui_event.h \
		src/ui/ui_types.h \
		fossil/deps/fossil/ui/
	@cp -p src/buildtool_config.h			fossil/deps/fossil/
	@cp -p src/fossil_engine.h				fossil/deps/fossil/
	@cp -p src/plugins/fsl_native/big_num_separator/big_num_separator.h \
		fossil/deps/fossil/plugins/fsl_native/big_num_separator/
	@cp -p src/plugins/fsl_native/torus_noise/torus_noise.h \
		fossil/deps/fossil/plugins/fsl_native/torus_noise/
	@cp -p src/plugins/fsl_native/torus_noise/torus_sample.h \
		fossil/deps/fossil/plugins/fsl_native/torus_noise/

archive-windows: package

archive-linux: package
	@tar -cf - $(ARCHIVE).tar | gzip -c > $(ARCHIVE).tar.gz
	@zip -ry $(ARCHIVE).zip $(NAME)

notify: package
	@echo Fossil Engine $(BUILD_TYPE) Build: $(FSL_ENGINE_VERSION)

clean:
	rm -rf $(DIR_OBJ)
	rm -rf $(DIR_OUT)/$(OUT0)*
	rm -rf $(NAME)
	rm -rf $(ARCHIVE)*
	$(MAKE) -C examples clean
