# PowerVM: a QEMU front end for Haiku/Renku that uses NVMM.
#   make        -> ./PowerVM (on Haiku or Renku)
#   make test   -> host-side unit tests (any OS)

NAME     := PowerVM
RDEF     := PowerVM.rdef
CXX      ?= g++
CXXFLAGS ?= -O2 -g
override CXXFLAGS += -std=c++17 -Wall -Wno-multichar -Isrc
SRCS     := src/App.cpp src/MainWindow.cpp src/MachineWindow.cpp src/Machine.cpp src/Icons.cpp \
            src/QemuArgs.cpp
LIBS     := -lbe -ltracker -lnetwork
INSTALL_DIR := $(shell finddir B_USER_NONPACKAGED_DIRECTORY 2>/dev/null)/apps

OBJS := $(patsubst %.cpp,obj/%.o,$(SRCS))

all: $(NAME)

obj/%.o: %.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -MMD -MP -c $< -o $@

-include $(OBJS:.o=.d)

$(NAME): $(OBJS) $(RDEF)
	$(CXX) $(LDFLAGS) $(OBJS) -o $@ $(LIBS)
	rc -o obj/$(NAME).rsrc $(RDEF)
	xres -o $@ obj/$(NAME).rsrc
	mimeset -f $@

test:
	@mkdir -p obj
	$(CXX) -std=c++17 -Wall -Isrc src/QemuArgs.cpp tests/test_qemuargs.cpp -o obj/test_qemuargs
	./obj/test_qemuargs

install: all
	mkdir -p "$(INSTALL_DIR)"
	cp $(NAME) "$(INSTALL_DIR)/"

clean:
	rm -rf obj $(NAME)

.PHONY: all test install clean
