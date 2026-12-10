EXAMPLES = game_hhc \
		   text_rendering \
		   composable_ui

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
		rm -rf "$$dir"/out/ "$$dir"/obj/; \
	done
