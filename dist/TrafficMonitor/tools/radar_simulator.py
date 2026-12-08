#!/usr/bin/env python3
"""Send protocol-compatible radar target frames to TrafficMonitor over UDP."""

import argparse
import random
import socket
import time


def _check_field(name, value, bits):
    if not isinstance(value, int) or value < 0 or value >= (1 << bits):
        raise ValueError("{} must be in [0, {}]".format(name, (1 << bits) - 1))


def encode_frame(
    object_id,
    length_m,
    width_m,
    longitudinal_distance_raw,
    lateral_distance_raw,
    longitudinal_velocity_raw,
    lateral_velocity_raw,
    dynamic_property_raw,
    rcs_raw,
):
    """Encode the protocol's 14-byte frame; distances and velocities are raw codes."""
    fields = (
        ("object_id", object_id, 8),
        ("length_m", length_m, 8),
        ("width_m", width_m, 8),
        ("longitudinal_distance_raw", longitudinal_distance_raw, 13),
        ("lateral_distance_raw", lateral_distance_raw, 11),
        ("longitudinal_velocity_raw", longitudinal_velocity_raw, 10),
        ("lateral_velocity_raw", lateral_velocity_raw, 9),
        ("dynamic_property_raw", dynamic_property_raw, 3),
        ("rcs_raw", rcs_raw, 8),
    )
    for name, value, bits in fields:
        _check_field(name, value, bits)

    packed = (
        (object_id << 56)
        | (longitudinal_distance_raw << 43)
        | (lateral_distance_raw << 32)
        | (longitudinal_velocity_raw << 22)
        | (lateral_velocity_raw << 13)
        | (dynamic_property_raw << 8)
        | rcs_raw
    )
    return (
        bytes((0xAA, 0xAA, length_m, width_m))
        + packed.to_bytes(8, byteorder="big")
        + bytes((0x55, 0x55))
    )


def _lane_positions(lane, targets):
    vehicle_indices = list(range(lane, targets, 4))
    count = len(vehicle_indices)
    randomizer = random.Random(0xB710 + lane * 131 + targets)
    minimum_gap = 8192 // count - 300
    extra_distance = 8192 - minimum_gap * count
    cut_points = sorted(randomizer.sample(range(extra_distance + 1), count - 1))
    boundaries = [0] + cut_points + [extra_distance]
    gaps = [
        minimum_gap + boundaries[index + 1] - boundaries[index]
        for index in range(count)
    ]
    randomizer.shuffle(gaps)

    positions = [randomizer.randrange(8192)]
    for gap in gaps[:-1]:
        positions.append((positions[-1] + gap) % 8192)
    return positions


def simulated_frame(
    sequence, target_index, speed=20.0, interval=0.1, targets=12
):
    if not 4 <= targets <= 16:
        raise ValueError("targets must be between 4 and 16")
    if not 0 <= target_index < targets:
        raise ValueError("target_index must be inside the configured target count")
    if speed <= 0 or interval <= 0:
        raise ValueError("speed and interval must be greater than zero")

    object_id = target_index + 1
    lane = target_index % 4
    lane_indices = list(range(lane, targets, 4))
    lane_slot = lane_indices.index(target_index)
    initial_distance = _lane_positions(lane, targets)[lane_slot]
    lane_speed = random.Random(0x511A + lane).uniform(0.75, 1.35)
    step = max(1, int(round(19.0 * speed * interval * lane_speed)))
    distance_long = (initial_distance + sequence * step) % 8192

    lane_center = int(round((3.5 - lane) * 2048 / 4))
    lateral_noise = random.Random(
        0x51A7 + target_index * 997 + sequence // 20
    ).randint(-10, 10)
    distance_lat = max(0, min(2047, lane_center + lateral_noise))

    velocity_long = (512 + sequence * 5 + target_index * 17) % 1024
    velocity_lat = (256 + sequence * 2 + target_index * 7) % 512
    return encode_frame(
        object_id=object_id,
        length_m=4 + target_index % 3,
        width_m=2 + target_index % 2,
        longitudinal_distance_raw=distance_long,
        lateral_distance_raw=distance_lat,
        longitudinal_velocity_raw=velocity_long,
        lateral_velocity_raw=velocity_lat,
        dynamic_property_raw=target_index % 8,
        rcs_raw=(120 + target_index * 13 + sequence) % 256,
    )


def parse_args():
    parser = argparse.ArgumentParser(
        description="通过 UDP 向 TrafficMonitor 发送 14 字节雷达模拟帧。"
    )
    parser.add_argument("--host", default="127.0.0.1", help="接收端 IPv4 地址")
    parser.add_argument("--port", type=int, default=5000, help="UDP 端口（默认 5000）")
    parser.add_argument(
        "--targets", type=int, default=12, help="每个周期的目标数（4-16，每条车道至少 1 辆）"
    )
    parser.add_argument("--interval", type=float, default=0.1, help="发送周期，单位秒")
    parser.add_argument(
        "--speed", type=float, default=20.0, help="模拟纵向移动速度倍率（默认 20 倍）"
    )
    parser.add_argument("--once", action="store_true", help="只发送一个周期后退出")
    args = parser.parse_args()

    if not 1 <= args.port <= 65535:
        parser.error("--port 必须在 1 到 65535 之间")
    if not 4 <= args.targets <= 16:
        parser.error("--targets 必须在 4 到 16 之间，以保证每条车道都有车辆")
    if args.interval <= 0:
        parser.error("--interval 必须大于 0")
    if args.speed <= 0:
        parser.error("--speed 必须大于 0")
    return args


def main():
    args = parse_args()
    destination = (args.host, args.port)
    sent = 0
    sequence = 0
    last_report = time.monotonic()

    with socket.socket(socket.AF_INET, socket.SOCK_DGRAM) as sender:
        print(
            "发送到 {}:{}；每周期 {} 个目标，周期 {} 秒，移动速度 {} 倍。按 Ctrl+C 停止。".format(
                args.host, args.port, args.targets, args.interval, args.speed
            ),
            flush=True,
        )
        try:
            while True:
                cycle_start = time.monotonic()
                for target_index in range(args.targets):
                    frame = simulated_frame(
                        sequence, target_index, args.speed, args.interval, args.targets
                    )
                    sender.sendto(frame, destination)
                    sent += 1

                sequence += 1
                now = time.monotonic()
                if args.once or now - last_report >= 1.0:
                    print("已发送 {} 帧".format(sent), flush=True)
                    last_report = now
                if args.once:
                    break

                remaining = args.interval - (time.monotonic() - cycle_start)
                if remaining > 0:
                    time.sleep(remaining)
        except KeyboardInterrupt:
            print("\n模拟发送已停止，共发送 {} 帧".format(sent), flush=True)


if __name__ == "__main__":
    main()
