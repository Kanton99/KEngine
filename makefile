PRESET=linux-debug
generate:
	cmake --preset $(PRESET)
build:
	cmake --build build/$(PRESET) --parallel

run: 
	./build/$(PRESET)/main/main

.PHONY: install run build
