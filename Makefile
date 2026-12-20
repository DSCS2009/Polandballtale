CXX := "C:/Program Files/RedPanda-Cpp/MinGW64/bin/g++.exe"
SDL := $(addsuffix /x86_64-w64-mingw32,$(addprefix .deps/,SDL3-3.4.22 SDL3_image-3.4.10 SDL3_ttf-3.2.2 SDL3_mixer-3.2.6))
JSON := .deps/jsoncpp-1.9.8
CRYPTO := .deps/cryptopp-CRYPTOPP_8_9_0
CPPFLAGS := -Isrc $(addprefix -I,$(addsuffix /include,$(SDL))) -I$(JSON)/include -I$(CRYPTO) -DCRYPTOPP_DISABLE_ASM -DNOMINMAX
CXXFLAGS := -std=c++17 -O2 -MMD -MP -ffunction-sections -fdata-sections -finput-charset=UTF-8 -fexec-charset=UTF-8
LDFLAGS := -static -Wl,--gc-sections $(addprefix -L,$(addsuffix /lib,$(SDL)))
LDLIBS := -lSDL3_image.dll -lSDL3_ttf.dll -lSDL3_mixer.dll -lSDL3.dll -lbcrypt -ladvapi32
CRYPTO_UNITS := cryptlib cpu integer algebra algparam allocate asn authenc filters fips140 gcm hrtimer misc modes mqueue nbtheory osrng queue randpool rdtables rijndael rng sha simple strciphr iterhash hmac pubkey primetab
DEPS := $(addprefix build/,$(addsuffix .o,$(CRYPTO_UNITS) json_reader json_writer json_value))
GAME := $(patsubst src/%.cpp,build/%.o,$(wildcard src/*.cpp))

.PHONY: all tests deps
all: build/Polandballtale.exe
tests: build/Tests.exe
deps: $(DEPS)
build/Polandballtale.exe: $(GAME) $(DEPS)
	$(CXX) $(LDFLAGS) -s -o $@ $^ $(LDLIBS)
build/Tests.exe: build/Tests.o $(filter-out build/main.o,$(GAME)) $(DEPS)
	$(CXX) $(LDFLAGS) -o $@ $^ $(LDLIBS)
build/%.o: src/%.cpp
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -Wall -Wextra -Wpedantic -c $< -o $@
build/Tests.o: tests/Tests.cpp
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -Wall -Wextra -Wpedantic -c $< -o $@
build/%.o: $(JSON)/src/lib_json/%.cpp
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -c $< -o $@
build/%.o: $(CRYPTO)/%.cpp
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -c $< -o $@
-include $(wildcard build/*.d)
