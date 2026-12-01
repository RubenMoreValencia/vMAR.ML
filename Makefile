CC ?= cc
AR ?= ar
CFLAGS ?= -std=c2x -O2 -Wall -Wextra -Wpedantic -Werror
CPPFLAGS ?= -Iinclude
LDFLAGS ?=
LDLIBS ?= -lm

BUILD := build
OBJS := $(BUILD)/status.o $(BUILD)/trace.o $(BUILD)/metrics.o $(BUILD)/regimes.o $(BUILD)/frontier.o $(BUILD)/base.o $(BUILD)/evaluation.o $(BUILD)/ffi.o $(BUILD)/meta_control.o $(BUILD)/meta_execution.o
LIB := $(BUILD)/libvmar_ml.a
TESTS := $(BUILD)/test_trace $(BUILD)/test_metrics $(BUILD)/test_regimes $(BUILD)/test_base $(BUILD)/test_evaluation $(BUILD)/test_ffi $(BUILD)/test_meta_control $(BUILD)/test_meta_execution

UNAME_S := $(shell uname -s)
ifeq ($(UNAME_S),Darwin)
SHARED_EXT := dylib
SHARED_LINK := -dynamiclib
else
SHARED_EXT := so
SHARED_LINK := -shared
endif
SHARED_LIB := $(BUILD)/libvmar_ml.$(SHARED_EXT)

.PHONY: all check oracle clean
all: $(LIB)

$(BUILD):
	mkdir -p $(BUILD)

$(BUILD)/status.o: src/status.c include/vmar_ml/status.h | $(BUILD)
	$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@

$(BUILD)/trace.o: src/trace.c include/vmar_ml/trace.h | $(BUILD)
	$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@

$(BUILD)/metrics.o: src/metrics.c include/vmar_ml/metrics.h include/vmar_ml/trace.h | $(BUILD)
	$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@

$(BUILD)/regimes.o: src/regimes.c include/vmar_ml/regimes.h include/vmar_ml/metrics.h | $(BUILD)
	$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@

$(BUILD)/frontier.o: src/frontier.c include/vmar_ml/frontier.h include/vmar_ml/regimes.h | $(BUILD)
	$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@

$(BUILD)/base.o: src/base.c include/vmar_ml/base.h include/vmar_ml/trace.h | $(BUILD)
	$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@

$(BUILD)/evaluation.o: src/evaluation.c include/vmar_ml/evaluation.h include/vmar_ml/trace.h | $(BUILD)
	$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@

$(BUILD)/ffi.o: src/ffi.c include/vmar_ml/ffi.h include/vmar_ml/base.h include/vmar_ml/evaluation.h | $(BUILD)
	$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@

$(BUILD)/meta_control.o: src/meta_control.c include/vmar_ml/meta_control.h | $(BUILD)
	$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@

$(BUILD)/meta_execution.o: src/meta_execution.c include/vmar_ml/meta_execution.h | $(BUILD)
	$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@

$(SHARED_LIB): $(LIB) src/ffi.c include/vmar_ml/ffi.h src/meta_control.c include/vmar_ml/meta_control.h src/meta_execution.c include/vmar_ml/meta_execution.h
	$(CC) $(CPPFLAGS) $(CFLAGS) -fPIC $(SHARED_LINK) \
	  src/status.c src/trace.c src/metrics.c src/regimes.c \
	  src/frontier.c src/base.c src/evaluation.c src/ffi.c src/meta_control.c src/meta_execution.c \
	  $(LDFLAGS) $(LDLIBS) -o $@

.PHONY: shared
shared: $(SHARED_LIB)

$(LIB): $(OBJS)
	$(AR) rcs $@ $(OBJS)

$(BUILD)/test_%: tests/test_%.c $(LIB)
	$(CC) $(CPPFLAGS) $(CFLAGS) $< $(LIB) $(LDFLAGS) $(LDLIBS) -o $@

$(BUILD)/test_regimes: tests/m03_fixture.h

$(BUILD)/test_base: tests/m04_fixture.h

$(BUILD)/test_evaluation: tests/m05_fixture.h

$(BUILD)/emit_metrics: tests/emit_metrics.c $(LIB)
	$(CC) $(CPPFLAGS) $(CFLAGS) $< $(LIB) $(LDFLAGS) $(LDLIBS) -o $@

$(BUILD)/emit_regimes: tests/emit_regimes.c tests/m03_fixture.h $(LIB)
	$(CC) $(CPPFLAGS) $(CFLAGS) $< $(LIB) $(LDFLAGS) $(LDLIBS) -o $@

$(BUILD)/emit_base: tests/emit_base.c tests/m04_fixture.h $(LIB)
	$(CC) $(CPPFLAGS) $(CFLAGS) $< $(LIB) $(LDFLAGS) $(LDLIBS) -o $@

$(BUILD)/emit_evaluation: tests/emit_evaluation.c tests/m05_fixture.h $(LIB)
	$(CC) $(CPPFLAGS) $(CFLAGS) $< $(LIB) $(LDFLAGS) $(LDLIBS) -o $@

$(BUILD)/emit_meta_control: tests/emit_meta_control.c $(LIB)
	$(CC) $(CPPFLAGS) $(CFLAGS) $< $(LIB) $(LDFLAGS) $(LDLIBS) -o $@

.PHONY: emit-mc-f2
emit-mc-f2: $(BUILD)/emit_meta_control
	$(BUILD)/emit_meta_control ML_MC_F1/cases $(BUILD)

# Runnable public C23 API example; no Python/R binding is implied.
$(BUILD)/example_evaluate_frozen: examples/c/01_evaluate_frozen.c $(LIB)
	$(CC) $(CPPFLAGS) $(CFLAGS) $< $(LIB) $(LDFLAGS) $(LDLIBS) -o $@

$(BUILD)/example_ffi_smoke: examples/c/02_ffi_smoke.c $(LIB)
	$(CC) $(CPPFLAGS) $(CFLAGS) $< $(LIB) $(LDFLAGS) $(LDLIBS) -o $@

$(BUILD)/example_meta_control: examples/c/03_meta_control.c $(LIB)
	$(CC) $(CPPFLAGS) $(CFLAGS) $< $(LIB) $(LDFLAGS) $(LDLIBS) -o $@

check: $(TESTS)
	$(BUILD)/test_trace
	$(BUILD)/test_metrics
	$(BUILD)/test_regimes
	$(BUILD)/test_base
	$(BUILD)/test_evaluation
	$(BUILD)/test_ffi
	$(BUILD)/test_meta_control
	$(BUILD)/test_meta_execution

# This target REQUIRES a separately available historical R module. It does
# not run as part of `check`; an unavailable R oracle is never called PASS.
R_ORACLE_FILE ?= ../ML.DSNeuralRNAS/R/ml_componentes_dinamicos.R
oracle: $(BUILD)/emit_metrics
	@test -f "$(R_ORACLE_FILE)" || (echo "Missing historical R module: $(R_ORACLE_FILE)" >&2; exit 2)
	@command -v Rscript >/dev/null || (echo "Rscript is required for independent oracle" >&2; exit 2)
	$(BUILD)/emit_metrics > $(BUILD)/metrics_c.csv
	Rscript reference/oracle_components.R "$(R_ORACLE_FILE)" $(BUILD)/metrics_c.csv

# R files may live anywhere: supply both absolute paths on macOS/RStudio.
R_REGIMES_FILE ?= ../ML.DSNeuralRNAS/R/ml_regimenes_aprendizaje.R
R_FRONTIERS_FILE ?= ../ML.DSNeuralRNAS/R/ml_fronteras_correccion.R
.PHONY: oracle-regimes
oracle-regimes: $(BUILD)/emit_regimes
	@test -f "$(R_REGIMES_FILE)" || (echo "Missing R regimes module: $(R_REGIMES_FILE)" >&2; exit 2)
	@test -f "$(R_FRONTIERS_FILE)" || (echo "Missing R frontiers module: $(R_FRONTIERS_FILE)" >&2; exit 2)
	@command -v Rscript >/dev/null || (echo "Rscript is required" >&2; exit 2)
	$(BUILD)/emit_regimes > $(BUILD)/regimes_c.csv
	Rscript reference/oracle_regimes.R "$(R_REGIMES_FILE)" "$(R_FRONTIERS_FILE)" $(BUILD)/regimes_c.csv

R_BASE_FILE ?= ../ML.DSNeuralRNAS/R/ml_base_dinamica_aprendida.R
.PHONY: oracle-base
oracle-base: $(BUILD)/emit_base
	@test -f "$(R_BASE_FILE)" || (echo "Missing historical R base module: $(R_BASE_FILE)" >&2; exit 2)
	@command -v Rscript >/dev/null || (echo "Rscript is required" >&2; exit 2)
	$(BUILD)/emit_base > $(BUILD)/base_c.csv
	Rscript reference/oracle_base.R "$(R_BASE_FILE)" $(BUILD)/base_c.csv

R_EVALUATION_FILE ?= ../ML.DSNeuralRNAS/R/ml_evaluacion_politicas_control.R
.PHONY: oracle-evaluation
oracle-evaluation: $(BUILD)/emit_evaluation
	@test -f "$(R_EVALUATION_FILE)" || (echo "Missing historical R evaluation module: $(R_EVALUATION_FILE)" >&2; exit 2)
	@command -v Rscript >/dev/null || (echo "Rscript is required" >&2; exit 2)
	$(BUILD)/emit_evaluation > $(BUILD)/evaluation_c.csv
	Rscript reference/oracle_evaluation.R "$(R_EVALUATION_FILE)" $(BUILD)/evaluation_c.csv

clean:
	rm -f $(OBJS) $(LIB) $(TESTS) $(SHARED_LIB) $(BUILD)/emit_metrics $(BUILD)/emit_regimes $(BUILD)/emit_base $(BUILD)/emit_evaluation $(BUILD)/emit_meta_control $(BUILD)/example_evaluate_frozen $(BUILD)/example_ffi_smoke $(BUILD)/example_meta_control $(BUILD)/metrics_c.csv $(BUILD)/regimes_c.csv $(BUILD)/base_c.csv $(BUILD)/evaluation_c.csv
