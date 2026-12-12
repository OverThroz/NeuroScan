# Makefile for the OCR Word Search Solver project (EPITA SAE S3)
#
# Constraints from the spec:
# - C language, compiles without error with -Wall -Wextra
# - Mandatory rules: all, clean

CC         = cc
CFLAGS     = -std=c11 -Wall -Wextra -Werror -pedantic -O2 -g -Iinclude
SDL_CFLAGS = $(shell pkg-config --cflags sdl2 SDL2_image)
SDL_LIBS   = $(shell pkg-config --libs sdl2 SDL2_image)
GTK_CFLAGS = $(shell pkg-config --cflags gtk+-3.0)
GTK_LIBS   = $(shell pkg-config --libs gtk+-3.0)
LDFLAGS    = -lm $(SDL_LIBS)

ifeq ($(ASAN),1)
CFLAGS  += -fsanitize=address -fno-omit-frame-pointer -O0
LDFLAGS += -fsanitize=address
endif

SRC_DIR = src
OBJ_DIR = obj

# --- OBJECTS ---

# Solver & Data Structures objects
SOLVER_OBJ = $(OBJ_DIR)/solver/grid.o \
             $(OBJ_DIR)/solver/wordlist.o \
             $(OBJ_DIR)/solver/solver.o \
             $(OBJ_DIR)/solver/reconstruction.o \
             $(OBJ_DIR)/solver/render.o

# Image & Segmentation objects
IMAGE_OBJ  = $(OBJ_DIR)/utils/image.o
PREPRO_OBJ = $(OBJ_DIR)/preprocessing/preprocessing.o
SEG_OBJ    = $(OBJ_DIR)/segmentation/segmentation.o

# GUI objects
GUI_OBJ = $(OBJ_DIR)/gui/gui.o \
          $(OBJ_DIR)/gui/gui_ocr.o \
          $(OBJ_DIR)/gui/gui_solve.o \
          $(OBJ_DIR)/gui/gui_ui.o

# Pipeline (Bridge) objects
BRIDGE_OBJ = $(OBJ_DIR)/pipeline/ocr_bridge.o
DRAW_OBJ   = $(OBJ_DIR)/pipeline/render_draw.o

# Neural Network objects
NN_OBJ       = $(OBJ_DIR)/neural_net/neural_net.o
NN_TRAIN_OBJ = $(OBJ_DIR)/tools/nn_train_main.o
NN_POC_OBJ   = $(OBJ_DIR)/tools/nn_poc_main.o

# Main tools objects
SOLVER_MAIN_OBJ   = $(OBJ_DIR)/tools/solver_main.o
PIPELINE_MAIN_OBJ = $(OBJ_DIR)/tools/pipeline_demo.o
SEGMENT_MAIN_OBJ  = $(OBJ_DIR)/tools/segment_main.o

PREPRO_MAIN_OBJ   = $(OBJ_DIR)/tools/preprocess_main.o

GUI_MAIN_OBJ 	  = $(OBJ_DIR)/tools/gui_main.o
EXTRACT_CELLS_OBJ = $(OBJ_DIR)/tools/extract_cells.o
BUILD_DATASET_OBJ = $(OBJ_DIR)/tools/build_dataset.o
TEST_OCR_OBJ 	  = $(OBJ_DIR)/tools/test_ocr.o

# Application Main object (Created for S2 integration)
APP_MAIN_OBJ      = $(OBJ_DIR)/tools/main_app.o

# Tests objects
TEST_SOLVER_OBJ = $(OBJ_DIR)/tests/test_solver.o
TEST_RECON_OBJ  = $(OBJ_DIR)/tests/test_reconstruction.o
TEST_RENDER_OBJ = $(OBJ_DIR)/tests/test_render.o
TEST_SEG_OBJ    = $(OBJ_DIR)/tests/test_segmentation.o

# --- BINARIES ---

SOLVER_BIN   = solver
PIPELINE_BIN = pipeline_demo
SEGMENT_BIN  = segment

PREPRO_BIN = preprocess
NN_POC_BIN = nn_poc
GUI_BIN = gui

NN_TRAIN_BIN = nn_train
EXTRACT_CELLS_BIN = extract_cells
BUILD_DATASET_BIN = build_dataset
TEST_OCR_BIN = test_ocr
# Main App
APP_BIN = neuroscan

TEST_SOLVER_BIN = test_solver
TEST_RECON_BIN  = test_reconstruction
TEST_RENDER_BIN = test_render
TEST_SEG_BIN    = test_segmentation

.PHONY: all clean test

all: $(SOLVER_BIN) $(PIPELINE_BIN) \
     $(SEGMENT_BIN) $(PREPRO_BIN) $(NN_POC_BIN) $(NN_TRAIN_BIN) $(APP_BIN) \
     $(EXTRACT_CELLS_BIN) $(BUILD_DATASET_BIN) \
	 $(TEST_OCR_BIN) $(GUI_BIN)

$(SOLVER_BIN): $(SOLVER_OBJ) $(SOLVER_MAIN_OBJ)
	$(CC) $(CFLAGS) -o $@ $^ $(LDFLAGS)

$(PIPELINE_BIN): $(SOLVER_OBJ) $(PIPELINE_MAIN_OBJ)
	$(CC) $(CFLAGS) -o $@ $^ $(LDFLAGS)

$(SEGMENT_BIN): $(SEG_OBJ) $(PREPRO_OBJ) $(IMAGE_OBJ) $(SEGMENT_MAIN_OBJ)
	$(CC) $(CFLAGS) -o $@ $^ $(LDFLAGS)

$(PREPRO_BIN): $(PREPRO_OBJ) $(IMAGE_OBJ) $(PREPRO_MAIN_OBJ)
	$(CC) $(CFLAGS) -o $@ $^ $(LDFLAGS)

$(NN_POC_BIN): $(NN_POC_OBJ)
	$(CC) $(CFLAGS) -o $@ $^ $(LDFLAGS)

$(NN_TRAIN_BIN): $(NN_OBJ) $(NN_TRAIN_OBJ)
	$(CC) $(CFLAGS) -o $@ $^ $(LDFLAGS)

$(EXTRACT_CELLS_BIN): $(EXTRACT_CELLS_OBJ) $(PREPRO_OBJ) $(SEG_OBJ) $(IMAGE_OBJ)
	$(CC) $(CFLAGS) -o $@ $^ $(LDFLAGS)

$(BUILD_DATASET_BIN): $(BUILD_DATASET_OBJ) $(IMAGE_OBJ)
	$(CC) $(CFLAGS) -o $@ $^ $(LDFLAGS)

$(TEST_OCR_BIN): $(TEST_OCR_OBJ) $(NN_OBJ) $(IMAGE_OBJ)
	$(CC) $(CFLAGS) -o $@ $^ $(LDFLAGS)

# La cible finale de l'application : branche tout ensemble !
$(APP_BIN): $(SOLVER_OBJ) $(SEG_OBJ) $(PREPRO_OBJ) $(IMAGE_OBJ) $(NN_OBJ) $(BRIDGE_OBJ) $(DRAW_OBJ) $(APP_MAIN_OBJ)
	$(CC) $(CFLAGS) -o $@ $^ $(LDFLAGS)

# Graphical interface
$(GUI_BIN): $(GUI_OBJ) $(GUI_MAIN_OBJ) $(IMAGE_OBJ) $(PREPRO_OBJ) $(DRAW_OBJ) \
	$(SEG_OBJ) $(SOLVER_OBJ) $(NN_OBJ)
	$(CC) $(CFLAGS) -o $@ $^ $(LDFLAGS) $(GTK_LIBS)

$(TEST_SOLVER_BIN): $(SOLVER_OBJ) $(TEST_SOLVER_OBJ)
	$(CC) $(CFLAGS) -o $@ $^ $(LDFLAGS)

$(TEST_RECON_BIN): $(SOLVER_OBJ) $(TEST_RECON_OBJ)
	$(CC) $(CFLAGS) -o $@ $^ $(LDFLAGS)

# --- COMPILATION RULES ---

# Dedicated rules for GUI files (GTK + SDL flags)
$(OBJ_DIR)/gui/%.o: $(SRC_DIR)/gui/%.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) $(SDL_CFLAGS) $(GTK_CFLAGS) -c $< -o $@

$(OBJ_DIR)/tools/gui_main.o: tools/gui_main.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) $(SDL_CFLAGS) $(GTK_CFLAGS) -c $< -o $@

# Generic rule for src/
$(OBJ_DIR)/%.o: $(SRC_DIR)/%.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) $(SDL_CFLAGS) -c $< -o $@

# Rule for tools/
$(OBJ_DIR)/tools/%.o: tools/%.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) $(SDL_CFLAGS) -c $< -o $@

# Rule for tests/
$(OBJ_DIR)/tests/%.o: tests/%.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) $(SDL_CFLAGS) -c $< -o $@


$(OBJ_DIR)/%.o: $(SRC_DIR)/%.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) $(SDL_CFLAGS) -c $< -o $@

# Rule for tools/
$(OBJ_DIR)/tools/%.o: tools/%.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) $(SDL_CFLAGS) -c $< -o $@

# Rule for tests/
$(OBJ_DIR)/tests/%.o: tests/%.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) $(SDL_CFLAGS) -c $< -o $@

# --- ACTIONS ---

test: $(TEST_SOLVER_BIN) $(TEST_RECON_BIN) $(TEST_RENDER_BIN) $(TEST_SEG_BIN)
	./$(TEST_SOLVER_BIN)
	./$(TEST_RECON_BIN)
	./$(TEST_RENDER_BIN)
	./$(TEST_SEG_BIN)

clean:
	rm -rf $(OBJ_DIR) $(SOLVER_BIN) $(PIPELINE_BIN) $(SEGMENT_BIN) \
	$(TEST_SOLVER_BIN) $(TEST_RECON_BIN) $(TEST_RENDER_BIN) \
	$(TEST_SEG_BIN) $(PREPRO_BIN) $(NN_POC_BIN) $(NN_TRAIN_BIN) \
	$(APP_BIN) $(GUI_BIN) $(EXTRACT_CELLS_BIN) $(BUILD_DATASET_BIN) \
	$(TEST_OCR_BIN) out out_gray.png out_bw.png out_rotated.png \
	resultat_final.png debug_bw.png
