import pytest

from analysis.analyze_results import analyze

SECOND = 32768


def energy(at, node, listen, samples):
    return f"{at * 1_000_000} {node} ENERGY 0 0 0 0 {listen * SECOND} {SECOND} {samples}"


def test_delivery_energy_and_window():
    result = analyze([
        "100000000 2 TX 1 D",   # before the measured window: ignored
        "400000000 2 TX 2 D",
        "400100000 1 RX 2 2 D 1 2400 5500 350 400",
        "400200000 1 RX 2 2 D 1 2400 5500 350 400",  # a duplicate counts once
        "500000000 2 TX 3 A",   # never arrives
        energy(360, 2, 360, 72),
        energy(420, 2, 420, 84),
        "some other output",
    ])
    assert result["reports_sent"] == 2
    assert result["delivered_percent"] == 50
    assert result["mean_hops"] == 1
    # Listening for all of one minute: 3 V x 18.8 mA x 60 s
    assert result["radio_listen_mj_per_min"] == pytest.approx(3384)
    assert result["total_mj_per_min"] == pytest.approx(3384)


def test_empty_log_is_an_error():
    with pytest.raises(ValueError):
        analyze(["nothing here"])
