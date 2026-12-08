import pathlib
import sys
import unittest
from unittest.mock import patch

sys.path.insert(0, str(pathlib.Path(__file__).resolve().parents[1] / "tools"))

from radar_simulator import encode_frame, parse_args, simulated_frame


class RadarSimulatorTests(unittest.TestCase):
    @staticmethod
    def decode_target(frame):
        distance = (frame[5] << 5) | (frame[6] >> 3)
        lateral = ((frame[6] & 0x07) << 8) | frame[7]
        lane = min(3, ((2048 - lateral) * 4) // 2048)
        return lane, distance

    def test_protocol_example_matches_documented_frame(self):
        frame = encode_frame(0, 11, 6, 2500, 1028, 512, 256, 0, 0x80)
        self.assertEqual(frame.hex(), "aaaa0b06004e2404802000805555")
        self.assertEqual(len(frame), 14)

    def test_simulator_produces_multiple_target_frames(self):
        frames = [simulated_frame(2, index, targets=16) for index in range(16)]
        self.assertEqual(len(frames), 16)
        self.assertTrue(all(len(frame) == 14 for frame in frames))
        self.assertEqual(len({frame[4] for frame in frames}), 16)

    def test_default_targets_cover_all_lanes_with_irregular_spacing(self):
        frames = [simulated_frame(20, index) for index in range(12)]
        by_lane = {lane: [] for lane in range(4)}
        for frame in frames:
            lane, distance = self.decode_target(frame)
            by_lane[lane].append(distance)

        self.assertTrue(all(len(positions) == 3 for positions in by_lane.values()))
        for positions in by_lane.values():
            positions.sort()
            gaps = [
                (positions[(index + 1) % len(positions)] - positions[index]) % 8192
                for index in range(len(positions))
            ]
            self.assertGreaterEqual(min(gaps), 2400)
            self.assertGreater(len(set(gaps)), 1)

    def test_vehicles_keep_safe_spacing_for_every_supported_count(self):
        for targets in (4, 8, 12, 16):
            for sequence in (0, 1, 25, 100):
                by_lane = {lane: [] for lane in range(4)}
                for index in range(targets):
                    lane, distance = self.decode_target(
                        simulated_frame(sequence, index, targets=targets)
                    )
                    by_lane[lane].append(distance)
                for positions in by_lane.values():
                    if len(positions) < 2:
                        continue
                    positions.sort()
                    gaps = [
                        (positions[(index + 1) % len(positions)] - positions[index]) % 8192
                        for index in range(len(positions))
                    ]
                    self.assertGreaterEqual(min(gaps), 1600)

    def test_lane_spacing_is_preserved_while_vehicles_move(self):
        for lane in range(4):
            indices = list(range(lane, 12, 4))
            before = [
                self.decode_target(simulated_frame(20, index))[1]
                for index in indices
            ]
            after = [
                self.decode_target(simulated_frame(21, index))[1]
                for index in indices
            ]
            before.sort()
            after.sort()
            self.assertEqual(
                [
                    (before[(index + 1) % len(before)] - before[index]) % 8192
                    for index in range(len(before))
                ],
                [
                    (after[(index + 1) % len(after)] - after[index]) % 8192
                    for index in range(len(after))
                ],
            )

    def test_lateral_sway_is_small_and_infrequent(self):
        for target_index in range(12):
            samples = [
                simulated_frame(sequence, target_index)
                for sequence in (0, 19, 20)
            ]
            laterals = [((frame[6] & 0x07) << 8) | frame[7] for frame in samples]
            self.assertEqual(laterals[0], laterals[1])
            self.assertLessEqual(abs(laterals[2] - laterals[1]), 20)

    def test_default_target_count_is_increased(self):
        with patch.object(sys, "argv", ["radar_simulator.py"]):
            args = parse_args()
        self.assertEqual(args.targets, 12)

    def test_speed_multiplier_increases_longitudinal_motion(self):
        slow = simulated_frame(1, 0, speed=1.0, interval=0.1)
        fast = simulated_frame(1, 0, speed=20.0, interval=0.1)
        slow_distance = (slow[5] << 5) | (slow[6] >> 3)
        fast_distance = (fast[5] << 5) | (fast[6] >> 3)
        self.assertGreater(fast_distance, slow_distance)

    def test_rejects_fields_that_do_not_fit_protocol(self):
        with self.assertRaises(ValueError):
            encode_frame(256, 4, 2, 0, 0, 0, 0, 0, 0)

    def test_rejects_target_counts_that_cannot_guarantee_lane_spacing(self):
        with self.assertRaises(ValueError):
            simulated_frame(1, 0, targets=17)


if __name__ == "__main__":
    unittest.main()
