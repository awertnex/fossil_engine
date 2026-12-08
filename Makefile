-include Makefile.prefix

ifeq ($(filter release,$(MAKECMDGOALS)),release)
	BUILD_TYPE = Release
	DIR_OBJ_BUILD = $(DIR_OBJ)/release
	FSL_CFLAGS += -Ofast \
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

ifeq ($(PLATFORM),windows) # platform: Windows
	FSL_LDFLAGS += -fdeclspec
	LDLIBS += -lgdi32 \
			  -lwinmm \
			  -mwindows
endif # platform

OUT0 = lib$(FSL_NAME).so
OUT1 = lib$(FSL_NAME).so.$(FSL_ENGINE_VERSION_MAJOR)
OUT2 = lib$(FSL_NAME).so.$(FSL_ENGINE_VERSION_MAJOR).$(FSL_ENGINE_VERSION_MINOR).$(FSL_ENGINE_VERSION_PATCH)
ARCHIVE = fossil_engine-$(FSL_ENGINE_VERSION)-$(PLATFORM_FULL)

SRC = external/glad/gl.c \
	  assets/assets.c \
	  assets/model.c \
	  assets/mesh/mesh.c \
	  assets/mesh/mesh_loader_fmesh.c \
	  assets/mesh/mesh_loader_gltf.c \
	  assets/mesh/mesh_loader_obj.c \
	  engine/engine.c \
	  engine/engine_assets.c \
	  engine/engine_deps_implementation.c \
	  file_io/file_io.c \
	  file_io/file_io_$(PLATFORM).c \
	  input/input.c \
	  input/input_key_codes.c \
	  logger/logger.c \
	  math/math.c \
	  math/perlin_noise.c \
	  memory/memory.c \
	  memory/memory_$(PLATFORM).c \
	  physics/collision.c \
	  physics/physics.c \
	  process/process_$(PLATFORM).c \
	  shaders/shaders.c \
	  shaders/shader_pre_processor.c \
	  string/string.c \
	  time/time.c \
	  time/time_$(PLATFORM).c \
	  ui/ui.c \
	  ui/ui_element.c \
	  ui/ui_event.c \
	  plugins/fsl_native/big_num_separator/big_num_separator.c \
	  plugins/fsl_native/torus_noise/torus_noise.c \
	  plugins/fsl_native/torus_noise/torus_sample.c

OBJ = $(patsubst %.c,$(DIR_OBJ_BUILD)/%.o,$(SRC))

.PHONY: all link release examples package archive-$(PLATFORM) clean

all: link package notify examples

$(DIR_OBJ_BUILD)/%.o: src/%.c
	@mkdir -p $(dir $@)
	$(CC) $(FSL_CFLAGS) $(CFLAGS) -MF $(@:.o=.d) -c $< -o $@

-include $(OBJ:.o=.d)

link: $(OBJ)
	$(CC) $(FSL_LDFLAGS) $(LDFLAGS) $^ -o $(FSL_DIR_OUT)/$(OUT2) $(LDLIBS)

release: link package archive-$(PLATFORM) notify

examples: notify
	$(MAKE) -C examples/

package: link
	@ln -sf $(OUT2) $(FSL_DIR_OUT)/$(OUT1)
	@ln -sf $(OUT1) $(FSL_DIR_OUT)/$(OUT0)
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
		fossil/$(FSL_DIR_OUT)/
	@cp -p 	README.md								fossil/
	@cp -p 	LICENSE version.txt						fossil/deps/fossil/
	@cp -p 	LICENSE version.txt						fossil/fossil/fossil/
	@cp -pr assets/									fossil/fossil/fossil/
	@cp -pr $(FSL_DIR_OUT)/*						fossil/$(FSL_DIR_OUT)/
	@cp -pr $(FSL_DIR_OUT)/*						fossil/fossil/
	@cp -pr $(DIR_SRC)/common/						fossil/deps/fossil/
	@cp -pr $(DIR_SRC)/external/buildtool/			fossil/deps/fossil/external/
	@cp -p	$(DIR_SRC)/external/glfw3.h				fossil/deps/fossil/external/
	@cp -p	$(DIR_SRC)/external/glad/gl.h			fossil/deps/fossil/external/glad/
	@cp -p	$(DIR_SRC)/external/glad/khrplatform.h	fossil/deps/fossil/external/glad/
	@cp -p	$(DIR_SRC)/assets/asset_types.h			fossil/deps/fossil/assets/
	@cp -p	$(DIR_SRC)/assets/assets.h				fossil/deps/fossil/assets/
	@cp -p	$(DIR_SRC)/assets/mesh/mesh.h			fossil/deps/fossil/assets/mesh/
	@cp -p	$(DIR_SRC)/engine/engine.h				fossil/deps/fossil/engine/
	@cp -p	$(DIR_SRC)/engine/engine_assets.h		fossil/deps/fossil/engine/
	@cp -p	$(DIR_SRC)/file_io/file_io.h			fossil/deps/fossil/file_io/
	@cp -p	$(DIR_SRC)/input/input.h				fossil/deps/fossil/input/
	@cp -p	$(DIR_SRC)/input/input_key_codes.h		fossil/deps/fossil/input/
	@cp -p	$(DIR_SRC)/logger/logger.h				fossil/deps/fossil/logger/
	@cp -p	$(DIR_SRC)/math/math.h \
		$(DIR_SRC)/math/matrix.h \
		$(DIR_SRC)/math/noise.h \
		$(DIR_SRC)/math/trigonometry.h \
		$(DIR_SRC)/math/vector.h \
		fossil/deps/fossil/math/
	@cp -p	$(DIR_SRC)/memory/memory.h				fossil/deps/fossil/memory/
	@cp -p	$(DIR_SRC)/memory/memory_types.h		fossil/deps/fossil/memory/
	@cp -p	$(DIR_SRC)/physics/collision.h			fossil/deps/fossil/physics/
	@cp -p	$(DIR_SRC)/physics/transform.h			fossil/deps/fossil/physics/
	@cp -p	$(DIR_SRC)/physics/physics_types.h		fossil/deps/fossil/physics/
	@cp -p	$(DIR_SRC)/process/process.h			fossil/deps/fossil/process/
	@cp -p	$(DIR_SRC)/shaders/shader_types.h		fossil/deps/fossil/shaders/
	@cp -p	$(DIR_SRC)/shaders/shaders.h			fossil/deps/fossil/shaders/
	@cp -p	$(DIR_SRC)/string/string.h				fossil/deps/fossil/string/
	@cp -p	$(DIR_SRC)/time/time.h					fossil/deps/fossil/time/
	@cp -p	$(DIR_SRC)/ui/ui.h \
		$(DIR_SRC)/ui/ui_config.h \
		$(DIR_SRC)/ui/ui_element.h \
		$(DIR_SRC)/ui/ui_event.h \
		$(DIR_SRC)/ui/ui_types.h \
		fossil/deps/fossil/ui/
	@cp -p	$(DIR_SRC)/buildtool_config.h			fossil/deps/fossil/
	@cp -p	$(DIR_SRC)/fossil_engine.h				fossil/deps/fossil/
	@cp -p	$(DIR_SRC)/plugins/fsl_native/big_num_separator/big_num_separator.h \
		fossil/deps/fossil/plugins/fsl_native/big_num_separator/
	@cp -p 	$(DIR_SRC)/plugins/fsl_native/torus_noise/torus_noise.h \
		fossil/deps/fossil/plugins/fsl_native/torus_noise/
	@cp -p 	$(DIR_SRC)/plugins/fsl_native/torus_noise/torus_sample.h \
		fossil/deps/fossil/plugins/fsl_native/torus_noise/

archive-windows: package

archive-linux: package
	@tar -cf - $(ARCHIVE).tar | gzip -c > $(ARCHIVE).tar.gz
	@zip -ry $(ARCHIVE).zip $(FSL_NAME)

notify: package
	@echo Fossil Engine $(BUILD_TYPE) Build: $(FSL_ENGINE_VERSION)

clean:
	rm -rf $(DIR_OBJ)
	rm -rf $(FSL_DIR_OUT)/$(OUT0)*
	rm -rf $(FSL_NAME)
	rm -rf $(ARCHIVE)*
	$(MAKE) -C examples clean
