#!/usr/bin/env python3
"""Frozen ML-MC-F1 mathematical fixtures; Python stdlib only.

This calculator transcribes the documented legacy R formulas independently.
It does NOT implement meta-control for vMAR.ML, nor establish R-C23 parity.
Run with --check after the initial generation to detect fixture drift.
"""

from __future__ import annotations

import argparse
import csv
import io
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
CASES = ROOT / "cases"

FACTOR = {
    "conservadora": (0.70, 0.90, 0.60, 0.50, 1.00),
    "reactiva": (0.60, 0.80, 0.50, 0.40, 1.02),
    "agresiva": (0.50, 0.65, 0.40, 0.30, 1.05),
}
EVENT_ACTION = {
    "frontera_gradiente_alto": (0, "reducir_eta_por_gradiente"),
    "frontera_meseta_presion": (1, "control_fino_eta"),
    "frontera_retroceso": (2, "reducir_eta_por_retroceso"),
    "frontera_oscilacion": (3, "amortiguar_eta"),
    "sin_frontera": (4, "mantener_o_liberar_eta"),
    "frontera_estabilizacion_parametrica": (1, "evaluar_parada"),
    "frontera_energia_alta": (1, "reducir_tension_aprendizaje"),
    "inicio_no_diagnosticable": (None, "observar"),
    "evento_desconocido": (None, "mantener_eta"),
}


def number(value: float) -> str:
    return format(value, ".16g")


def decision(policy: str, event: str, eta_ref: float, eta_min=1e-5, eta_max=0.1):
    idx, action = EVENT_ACTION[event]
    factor = 1.0 if idx is None else FACTOR[policy][idx]
    return action, factor, max(eta_min, min(eta_ref * factor, eta_max))


def frontier(loss_prev, loss, grad, velocity, delta_tol=1e-4,
             grad_high=0.5, grad_low=0.01, velocity_low=1e-4):
    if loss_prev is None:
        return "inicio_no_diagnosticable", "inicio_no_diagnosticable", "baja"
    delta = loss - loss_prev
    event, regime, severity = "sin_frontera", "descenso_dirigido", "baja"
    if grad >= grad_high:
        event, regime, severity = "frontera_gradiente_alto", "descenso_dirigido", "alta"
    if abs(delta) <= delta_tol and grad > grad_low:
        event, regime, severity = "frontera_meseta_presion", "meseta_con_presion", "media"
    if delta > delta_tol:
        event, regime, severity = "frontera_retroceso", "retroceso_local", "alta"
    if abs(delta) <= delta_tol and grad <= grad_low and velocity <= velocity_low:
        event, regime, severity = (
            "frontera_estabilizacion_parametrica", "estabilizacion_parametrica", "media"
        )
    return event, regime, severity


def normalise(values, invert=False):
    lower, upper = min(values), max(values)
    # Historical ml_normalizar_01: constant vector => all 1, then invert.
    raw = [1.0] * len(values) if upper == lower else [
        (x - lower) / (upper - lower) for x in values
    ]
    return [1.0 - x for x in raw] if invert else raw


def score(rows, weights):
    parts = [normalise([float(row[name]) for row in rows], invert)
             for name, invert, _weight in weights]
    values = [sum(part[i] * weights[j][2] for j, part in enumerate(parts))
              for i in range(len(rows))]
    # Stable order matches R's order(-score) when there are no ties.
    order = sorted(range(len(rows)), key=lambda i: -values[i])
    ranks = [0] * len(rows)
    for rank, i in enumerate(order, 1):
        ranks[i] = rank
    return values, ranks


def is_pareto(rows, i):
    minim = ("loss_final", "grad_final", "prop_eta_min", "prop_eta_baja", "rango_eta")
    for j in range(len(rows)):
        if i == j:
            continue
        all_min = all(float(rows[j][k]) <= float(rows[i][k]) for k in minim)
        all_max = float(rows[j]["reduccion_rel"]) >= float(rows[i]["reduccion_rel"])
        strict = any(float(rows[j][k]) < float(rows[i][k]) for k in minim) or (
            float(rows[j]["reduccion_rel"]) > float(rows[i]["reduccion_rel"])
        )
        if all_min and all_max and strict:
            return False
    return True


def csv_file(filename: str, fields, rows, *, check: bool):
    stream = io.StringIO(newline="")
    writer = csv.DictWriter(stream, fieldnames=fields, lineterminator="\n")
    writer.writeheader()
    writer.writerows(rows)
    expected = stream.getvalue()
    path = CASES / filename
    if check:
        if not path.is_file() or path.read_text(encoding="utf-8") != expected:
            raise SystemExit(f"FAIL: fixture differs from frozen contract: {path}")
    else:
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_text(expected, encoding="utf-8", newline="")
    print(f"{'CHECK' if check else 'WRITE'} {filename}: {len(rows)} rows")


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--check", action="store_true", help="verify committed fixtures")
    args = parser.parse_args()

    direct = []
    for policy in FACTOR:
        for event in EVENT_ACTION:
            eta_ref = 0.03
            act, fac, eta = decision(policy, event, eta_ref)
            direct.append(dict(
                case_id=f"ACT_{len(direct)+1:02d}", policy=policy, event=event,
                regime="no_utilizado_por_funcion_R", eta_reference=number(eta_ref),
                eta_min="1e-05", eta_max="0.1", expected_action=act,
                expected_factor=number(fac), expected_eta=number(eta),
            ))
    for policy, event, eta_ref in (
        ("agresiva", "sin_frontera", 0.099),
        ("reactiva", "frontera_oscilacion", 0.000012),
    ):
        act, fac, eta = decision(policy, event, eta_ref)
        direct.append(dict(
            case_id=f"ACT_{len(direct)+1:02d}", policy=policy, event=event,
            regime="no_utilizado_por_funcion_R", eta_reference=number(eta_ref),
            eta_min="1e-05", eta_max="0.1", expected_action=act,
            expected_factor=number(fac), expected_eta=number(eta),
        ))
    csv_file("01_decisions.csv", list(direct[0]), direct, check=args.check)

    frontier_inputs = [
        ("FRO_01", None, 1, .7, .0),
        ("FRO_02", 1, .99, .7, .02),
        ("FRO_03", 1, 1.00005, .2, .02),
        ("FRO_04", 1, 1.01, .2, .02),
        ("FRO_05", 1, 1.00001, .004, .00002),
        ("FRO_06", 1, .98, .2, .02),
        ("FRO_07", 1, 1.02, .7, .02),
        ("FRO_08", 1, 1.00005, .6, .02),
        ("FRO_09", 1, 1.00005, .005, .001),
        ("FRO_10", 1, 1.00005, .005, .00005),
    ]
    fronts = []
    for case_id, prev, current, grad, vel in frontier_inputs:
        event, regime, severity = frontier(prev, current, grad, vel)
        fronts.append(dict(
            case_id=case_id, loss_previous="" if prev is None else number(prev),
            loss_current=number(current), gradient_norm=number(grad),
            parameter_velocity=number(vel), delta_tolerance="0.0001",
            high_gradient_tolerance="0.5", low_gradient_tolerance="0.01",
            low_velocity_tolerance="0.0001", expected_event=event,
            expected_regime=regime, expected_severity=severity,
        ))
    csv_file("02_frontiers_online.csv", list(fronts[0]), fronts, check=args.check)

    sequence = []
    events = (
        "inicio_no_diagnosticable", "sin_frontera", "frontera_gradiente_alto",
        "frontera_retroceso", "sin_frontera", "frontera_meseta_presion",
        "frontera_estabilizacion_parametrica",
    )
    for policy in FACTOR:
        for mode in ("local", "recursivo"):
            eta_previous = 0.03
            for k, event in enumerate(events, 1):
                eta_reference = 0.03 if mode == "local" else eta_previous
                action, factor, eta_next = decision(policy, event, eta_reference)
                sequence.append(dict(
                    case_id=f"SEQ_{len(sequence)+1:02d}", policy=policy, mode=mode,
                    k=k, event=event, eta_base="0.03",
                    eta_previous=number(eta_previous), eta_reference=number(eta_reference),
                    expected_action=action, expected_factor=number(factor),
                    expected_eta=number(eta_next),
                ))
                if mode == "recursivo":
                    eta_previous = eta_next
    csv_file("03_sequences.csv", list(sequence[0]), sequence, check=args.check)

    indicators = [
        ("ARM_A", .80, .60, .40, .10, .20, .010),
        ("ARM_B", .65, .48, .20, .45, .55, .030),
        ("ARM_C", .95, .80, .55, .05, .12, .040),
        ("ARM_D", 1.10, .20, .80, .70, .78, .080),
        ("ARM_E", .75, .65, .30, .15, .14, .020),
    ]
    rows = [dict(
        id_meta=arm, loss_final=number(loss), reduccion_rel=number(reduct),
        grad_final=number(grad), prop_eta_min=number(prop_min),
        prop_eta_baja=number(prop_low), rango_eta=number(eta_range),
        mejora_vs_base=number(1.0 - loss), baseline_loss_final="1",
    ) for arm, loss, reduct, grad, prop_min, prop_low, eta_range in indicators]
    csv_file("04_rank_indicators.csv", list(rows[0]), rows, check=args.check)

    meta_weights = [
        ("loss_final", True, .35), ("reduccion_rel", False, .20),
        ("grad_final", True, .15), ("prop_eta_min", True, .15),
        ("prop_eta_baja", True, .10), ("rango_eta", True, .05),
    ]
    opt_weights = [
        ("loss_final", True, .30), ("mejora_vs_base", False, .20),
        ("reduccion_rel", False, .15), ("grad_final", True, .10),
        ("prop_eta_min", True, .10), ("prop_eta_baja", True, .10),
        ("rango_eta", True, .05),
    ]
    sm, rm = score(rows, meta_weights)
    so, ro = score(rows, opt_weights)
    ranking = [dict(
        id_meta=row["id_meta"], expected_score_meta=number(sm[i]),
        expected_rank_meta=rm[i], expected_score_opt=number(so[i]),
        expected_rank_opt=ro[i], expected_pareto=str(is_pareto(rows, i)).upper(),
    ) for i, row in enumerate(rows)]
    csv_file("05_rank_expected.csv", list(ranking[0]), ranking, check=args.check)

    grid = []
    for grad_high in (.4, .5, .7):
        for mode in ("local", "recursivo"):
            for policy in FACTOR:
                grid.append(dict(
                    row_index=len(grid)+1, tipo_politica=policy, modo_eta=mode,
                    eta_base="0.03", eta_min="1e-05", eta_max="0.08",
                    tol_grad_alto=number(grad_high), tol_delta="0.0001",
                    tol_grad_bajo="0.01", tol_vel_baja="0.0001",
                ))
    csv_file("06_meta_grid.csv", list(grid[0]), grid, check=args.check)

    invalid = [
        ("INV_01", "invalid_policy"),
        ("INV_02", "eta_base_zero"),
        ("INV_03", "eta_limits_inverted"),
        ("INV_04", "eta_current_negative"),
        ("INV_05", "grid_bad_mode"),
        ("INV_06", "opt_max_configs_zero"),
    ]
    csv_file("07_rejection_cases.csv", ["case_id", "call_id", "expected"],
             [dict(case_id=i, call_id=call, expected="error") for i, call in invalid],
             check=args.check)

    print("ML-MC-F1 frozen mathematical bank PASS (R and C23 parity NOT EXECUTED)")


if __name__ == "__main__":
    main()
