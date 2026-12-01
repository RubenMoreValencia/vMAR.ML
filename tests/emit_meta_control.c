/* ML-MC-F2: execute the C23 public API against frozen F1 input records.
 * Emits C-COMPUTED values, not copied expected CSV values.
 * Usage: build/emit_meta_control ML_MC_F1/cases build
 */
#include "vmar_ml/meta_control.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define FIELD_LIMIT 20
#define LINE_LIMIT 2048
#define MAX_ARMS 64

static void require(int ok, const char *message) {
    if (!ok) { fprintf(stderr, "ML-MC-F2 EMIT ERROR: %s\n", message); exit(2); }
}
static FILE *open_named(const char *dir, const char *name, const char *mode) {
    char path[1024];
    int length = snprintf(path, sizeof(path), "%s/%s", dir, name);
    require(length > 0 && (size_t)length < sizeof(path), "path too long");
    FILE *fp = fopen(path, mode);
    require(fp != NULL, path);
    return fp;
}
/* Deliberately minimal CSV reader: F1's frozen fixtures contain no quoting.
 * The empty previous-loss field is retained, not silently shifted. */
static int read_fields(FILE *fp, char *buffer, char **fields, int n) {
    if (!fgets(buffer, LINE_LIMIT, fp)) return 0;
    size_t length = strlen(buffer);
    require(length && (buffer[length - 1] == '\n' || feof(fp)), "line too long");
    while (length && (buffer[length - 1] == '\n' || buffer[length - 1] == '\r'))
        buffer[--length] = '\0';
    int count = 0;
    fields[count++] = buffer;
    for (char *p = buffer; *p; ++p) {
        if (*p == ',') {
            require(count < n, "too many CSV fields");
            *p = '\0';
            fields[count++] = p + 1;
        }
    }
    require(count == n, "incorrect CSV field count");
    return 1;
}
static double numeric(const char *value) {
    char *end = NULL;
    require(*value != '\0', "missing numeric value");
    double number = strtod(value, &end);
    require(end != value && *end == '\0' && isfinite(number), "invalid numeric value");
    return number;
}
static vmar_ml_mc_policy policy_id(const char *p) {
    for (int i = 0; i < 3; ++i)
        if (strcmp(vmar_ml_mc_policy_id((vmar_ml_mc_policy)i), p) == 0)
            return (vmar_ml_mc_policy)i;
    require(0, "invalid policy name");
    return VMAR_ML_MC_CONSERVATIVE;
}
static vmar_ml_mc_eta_mode mode_id(const char *m) {
    for (int i = 0; i < 2; ++i)
        if (strcmp(vmar_ml_mc_mode_id((vmar_ml_mc_eta_mode)i), m) == 0)
            return (vmar_ml_mc_eta_mode)i;
    require(0, "invalid mode name");
    return VMAR_ML_MC_LOCAL;
}
static vmar_ml_mc_event event_id(const char *e) {
    for (int i = 0; i < 9; ++i)
        if (strcmp(vmar_ml_mc_event_id((vmar_ml_mc_event)i), e) == 0)
            return (vmar_ml_mc_event)i;
    require(0, "invalid event name");
    return VMAR_ML_MC_UNKNOWN_EVENT;
}

static int emit_decisions(const char *input_dir, const char *output_dir) {
    FILE *in = open_named(input_dir, "01_decisions.csv", "r");
    FILE *out = open_named(output_dir, "mc_f2_decisions_c.csv", "w");
    char line[LINE_LIMIT]; char *f[10];
    require(read_fields(in, line, f, 10), "decisions header");
    fputs("case_id,policy,event,action,eta_reference,factor,eta_proposed\n", out);
    int n = 0;
    while (read_fields(in, line, f, 10)) {
        vmar_ml_mc_policy p = policy_id(f[1]);
        vmar_ml_mc_event e = event_id(f[2]);
        double eta = numeric(f[4]);
        vmar_ml_mc_policy_config cfg = {.struct_size = sizeof(cfg)};
        vmar_ml_mc_decision result = {.struct_size = sizeof(result)};
        require(vmar_ml_mc_policy_legacy(p, VMAR_ML_MC_RECURSIVE, &cfg) == VMAR_ML_OK,
                "policy defaults");
        cfg.eta_min = numeric(f[5]); cfg.eta_max = numeric(f[6]);
        require(vmar_ml_mc_decide(&cfg, e, eta, &result) == VMAR_ML_OK,
                "decision call");
        fprintf(out, "%s,%s,%s,%s,%.17g,%.17g,%.17g\n", f[0], f[1],
                result.event_id, result.action_id, result.eta_reference,
                result.factor, result.eta_proposed);
        ++n;
    }
    fclose(in); fclose(out);
    return n;
}

static int emit_frontiers(const char *input_dir, const char *output_dir) {
    FILE *in = open_named(input_dir, "02_frontiers_online.csv", "r");
    FILE *out = open_named(output_dir, "mc_f2_frontiers_c.csv", "w");
    char line[LINE_LIMIT]; char *f[12];
    require(read_fields(in, line, f, 12), "frontiers header");
    fputs("case_id,event,regime,severity,delta_available,delta_loss\n", out);
    int n = 0;
    while (read_fields(in, line, f, 12)) {
        vmar_ml_mc_policy_config cfg = {.struct_size = sizeof(cfg)};
        vmar_ml_mc_observation obs = {.struct_size = sizeof(obs)};
        vmar_ml_mc_classification result = {.struct_size = sizeof(result)};
        require(vmar_ml_mc_policy_legacy(VMAR_ML_MC_CONSERVATIVE, VMAR_ML_MC_LOCAL, &cfg)
                == VMAR_ML_OK, "frontier defaults");
        cfg.tol_delta = numeric(f[5]); cfg.tol_grad_high = numeric(f[6]);
        cfg.tol_grad_low = numeric(f[7]); cfg.tol_velocity_low = numeric(f[8]);
        obs.has_previous_loss = (*f[1] != '\0');
        if (obs.has_previous_loss) obs.previous_loss = numeric(f[1]);
        obs.loss = numeric(f[2]); obs.gradient_norm = numeric(f[3]);
        obs.parameter_velocity = numeric(f[4]);
        require(vmar_ml_mc_classify_online(&cfg, &obs, &result) == VMAR_ML_OK,
                "classify call");
        fprintf(out, "%s,%s,%s,%s,%d,", f[0],
                vmar_ml_mc_event_id(result.event), vmar_ml_mc_regime_id(result.regime),
                vmar_ml_mc_severity_id(result.severity), result.has_delta_loss);
        if (result.has_delta_loss) fprintf(out, "%.17g", result.delta_loss);
        fputc('\n', out);
        ++n;
    }
    fclose(in); fclose(out);
    return n;
}

static int emit_sequences(const char *input_dir, const char *output_dir) {
    FILE *in = open_named(input_dir, "03_sequences.csv", "r");
    FILE *out = open_named(output_dir, "mc_f2_sequences_c.csv", "w");
    char line[LINE_LIMIT]; char *f[11];
    require(read_fields(in, line, f, 11), "sequences header");
    fputs("case_id,policy,mode,event,action,eta_reference,factor,eta_proposed\n", out);
    int n = 0;
    while (read_fields(in, line, f, 11)) {
        vmar_ml_mc_policy p = policy_id(f[1]);
        vmar_ml_mc_eta_mode m = mode_id(f[2]);
        vmar_ml_mc_policy_config cfg = {.struct_size = sizeof(cfg)};
        vmar_ml_mc_decision result = {.struct_size = sizeof(result)};
        require(vmar_ml_mc_policy_legacy(p, m, &cfg) == VMAR_ML_OK, "sequence defaults");
        cfg.eta_base = numeric(f[5]);
        require(vmar_ml_mc_decide(&cfg, event_id(f[4]), numeric(f[6]), &result)
                == VMAR_ML_OK, "sequence call");
        fprintf(out, "%s,%s,%s,%s,%s,%.17g,%.17g,%.17g\n", f[0], f[1], f[2],
                result.event_id, result.action_id, result.eta_reference,
                result.factor, result.eta_proposed);
        ++n;
    }
    fclose(in); fclose(out);
    return n;
}

static int emit_ranks(const char *input_dir, const char *output_dir) {
    FILE *in = open_named(input_dir, "04_rank_indicators.csv", "r");
    FILE *out = open_named(output_dir, "mc_f2_rank_c.csv", "w");
    char line[LINE_LIMIT]; char *f[9];
    vmar_ml_mc_rank_arm arms[MAX_ARMS] = {{0}};
    vmar_ml_mc_rank_result result[MAX_ARMS] = {{0}};
    char ids[MAX_ARMS][128];
    require(read_fields(in, line, f, 9), "rank header");
    size_t n = 0;
    double baseline = 0.0;
    while (read_fields(in, line, f, 9)) {
        require(n < MAX_ARMS && strlen(f[0]) < sizeof(ids[n]), "rank arm overflow");
        strcpy(ids[n], f[0]);
        arms[n].struct_size = sizeof(arms[n]); arms[n].arm_id = ids[n];
        arms[n].comparable = 1;
        arms[n].loss_final = numeric(f[1]); arms[n].reduction_rel = numeric(f[2]);
        arms[n].grad_final = numeric(f[3]); arms[n].prop_eta_min = numeric(f[4]);
        arms[n].prop_eta_low = numeric(f[5]); arms[n].eta_range = numeric(f[6]);
        if (n == 0) baseline = numeric(f[8]);
        require(fabs(baseline - numeric(f[8])) < 1e-14, "incompatible baselines");
        result[n].struct_size = sizeof(result[n]);
        ++n;
    }
    require(vmar_ml_mc_rank(arms, n, baseline, result, n) == VMAR_ML_OK,
            "rank call");
    fputs("id_meta,score_meta,rank_meta,score_opt,rank_opt,pareto,improvement_vs_base\n", out);
    for (size_t i = 0; i < n; ++i)
        fprintf(out, "%s,%.17g,%zu,%.17g,%zu,%s,%.17g\n",
                ids[i], result[i].score_meta, result[i].rank_meta,
                result[i].score_opt, result[i].rank_opt,
                result[i].pareto ? "TRUE" : "FALSE", result[i].improvement_vs_base);
    fclose(in); fclose(out);
    return (int)n;
}

static int emit_grid(const char *output_dir) {
    FILE *out = open_named(output_dir, "mc_f2_grid_c.csv", "w");
    vmar_ml_mc_grid_item rows[18] = {{0}};
    size_t required = 0;
    require(vmar_ml_mc_grid_legacy(NULL, 0, &required) == VMAR_ML_OK
            && required == 18, "grid query");
    require(vmar_ml_mc_grid_legacy(rows, 18, &required) == VMAR_ML_OK,
            "grid computation");
    fputs("row_index,tipo_politica,modo_eta,eta_base,eta_min,eta_max,tol_grad_alto,tol_delta,tol_grad_bajo,tol_vel_baja\n", out);
    for (size_t i = 0; i < required; ++i) {
        const vmar_ml_mc_policy_config *c = &rows[i].config;
        fprintf(out, "%zu,%s,%s,%.17g,%.17g,%.17g,%.17g,%.17g,%.17g,%.17g\n",
                rows[i].row_index, vmar_ml_mc_policy_id(c->policy),
                vmar_ml_mc_mode_id(c->mode), c->eta_base, c->eta_min,
                c->eta_max, c->tol_grad_high, c->tol_delta,
                c->tol_grad_low, c->tol_velocity_low);
    }
    fclose(out);
    return (int)required;
}

int main(int argc, char **argv) {
    require(argc == 3, "usage: emit_meta_control input_f1_dir output_dir");
    int d = emit_decisions(argv[1], argv[2]);
    int f = emit_frontiers(argv[1], argv[2]);
    int s = emit_sequences(argv[1], argv[2]);
    int r = emit_ranks(argv[1], argv[2]);
    int g = emit_grid(argv[2]);
    require(d == 29 && f == 10 && s == 42 && r == 5 && g == 18,
            "frozen bank case counts changed");
    fprintf(stderr, "ML-MC-F2 C23 emission PASS: decisions=%d frontiers=%d sequences=%d arms=%d grid=%d\n",
            d, f, s, r, g);
    return 0;
}
