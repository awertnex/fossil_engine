EXAMPLES = composable_ui \
		   game_hhc \
		   text_rendering

.PHONY: all build-composable-ui build-game-hhc build-text-rendering clean

all: build-composable-ui build-game-hhc build-text-rendering

build-composable-ui:
	$(MAKE) -C composable_ui

build-game-hhc:
	$(MAKE) -C game_hhc

build-text-rendering:
	$(MAKE) -C text_rendering

clean:
	for dir in */; do \
		rm -rf ./out/ ./obj/; \
	done
