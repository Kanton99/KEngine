PRESET=linux-debug
generate:
	cmake --preset $(PRESET)
build:
	cmake --build build/$(PRESET) --parallel

run: 
	./build/$(PRESET)/KEngine

.PHONY: install run build
