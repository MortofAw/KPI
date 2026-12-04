#!/usr/bin/env python3

import rclpy
from rclpy.node import Node

import numpy as np
import matplotlib.pyplot as plt


KP = 5.0
T = 0.05
AMAX = 0.5
XTARGET = 0.05
SIM_TIME = 8.0


def simulate(kp, period, actuation_delay, feedback_delay, predictor):
    steps = int(SIM_TIME / period) + 1

    x = 0.0
    v = 0.0

    x_history = [x]
    v_history = [v]
    time_history = [0.0]

    act_steps = round(actuation_delay / period)
    feedback_steps = round(feedback_delay / period)

    command_queue = [0.0] * act_steps
    feedback_queue = [(x, v)] * feedback_steps

    for i in range(1, steps):
        if feedback_steps > 0:
            x_meas, v_meas = feedback_queue.pop(0)
            feedback_queue.append((x, v))
        else:
            x_meas, v_meas = x, v

        dt_loop = actuation_delay + feedback_delay

        if predictor:
            x_est = x_meas + v_meas * dt_loop
        else:
            x_est = x_meas

        error = XTARGET - x_est
        v_command = kp * error

        if act_steps > 0:
            command_queue.append(v_command)
            delayed_command = command_queue.pop(0)
        else:
            delayed_command = v_command

        acceleration = np.clip(
            (delayed_command - v) / period,
            -AMAX,
            AMAX
        )

        v += acceleration * period
        x += v * period

        x_history.append(x)
        v_history.append(v)
        time_history.append(i * period)

    return (
        np.array(time_history),
        np.array(x_history),
        np.array(v_history)
    )


class DelayControllerSimulation(Node):

    def __init__(self):
        super().__init__('delay_controller_simulation')

        scenarios = [
            ('Без затримок', 0.0, 0.0, False),
            ('Із затримками', 0.10, 0.05, False),
            ('З предиктором', 0.10, 0.05, True)
        ]

        results = []

        for name, act_delay, fb_delay, predictor in scenarios:
            result = simulate(
                KP, T, act_delay, fb_delay, predictor
            )
            results.append((name, result))

            time, position, velocity = result
            overshoot = max(0.0, np.max(position) - XTARGET)

            self.get_logger().info(
                f'{name}: max position={np.max(position):.5f} rad, '
                f'overshoot={overshoot:.5f} rad'
            )

        fig, axes = plt.subplots(2, 1, figsize=(10, 8))

        for name, result in results:
            time, position, velocity = result
            axes[0].plot(time, position, label=name)
            axes[1].plot(time, velocity, label=name)

        axes[0].axhline(
            XTARGET, linestyle='--', color='black', label='Ціль'
        )
        axes[0].set_ylabel('Положення, рад')
        axes[0].grid()
        axes[0].legend()

        axes[1].set_xlabel('Час, с')
        axes[1].set_ylabel('Швидкість, рад/с')
        axes[1].grid()
        axes[1].legend()

        plt.tight_layout()
        plt.savefig('/ros2_ws/delay_simulation.png', dpi=150)

        self.get_logger().info(
            'Графік збережено: /ros2_ws/delay_simulation.png'
        )

        self.analyze_parameters()

    def analyze_parameters(self):
        self.get_logger().info('Аналіз впливу Kp:')

        for kp in [2.5, 5.0, 10.0]:
            time, position, velocity = simulate(
                kp, T, 0.10, 0.05, False
            )
            self.get_logger().info(
                f'Kp={kp}: max x={np.max(position):.5f} rad'
            )

        self.get_logger().info('Аналіз впливу T:')

        for period in [0.025, 0.05, 0.10]:
            time, position, velocity = simulate(
                KP, period, 0.10, 0.05, False
            )
            self.get_logger().info(
                f'T={period:.3f} s: max x={np.max(position):.5f} rad'
            )

        self.get_logger().info('Аналіз впливу dt_loop:')

        for act_delay in [0.0, 0.05, 0.10, 0.15]:
            time, position, velocity = simulate(
                KP, T, act_delay, 0.05, False
            )
            self.get_logger().info(
                f'dt_loop={act_delay + 0.05:.2f} s: '
                f'max x={np.max(position):.5f} rad'
            )


def main():
    rclpy.init()
    node = DelayControllerSimulation()
    plt.show()
    node.destroy_node()
    rclpy.shutdown()


if __name__ == '__main__':
    main()

