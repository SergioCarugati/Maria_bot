import GameController
import SwiftUI

class GameControllerManager: ObservableObject {
    @Published var connectedControllers: [GCController] = []
    weak var emulatorState: EmulatorState?
    private var buttonStates: [NDSButton: Bool] = [:]

    init() {
        setupNotifications()
        connectExistingControllers()
    }

    private func setupNotifications() {
        NotificationCenter.default.addObserver(
            self, selector: #selector(controllerConnected),
            name: .GCControllerDidConnect, object: nil
        )
        NotificationCenter.default.addObserver(
            self, selector: #selector(controllerDisconnected),
            name: .GCControllerDidDisconnect, object: nil
        )
    }

    private func connectExistingControllers() {
        for controller in GCController.controllers() {
            setupController(controller)
        }
    }

    @objc private func controllerConnected(_ notification: Notification) {
        guard let controller = notification.object as? GCController else { return }
        setupController(controller)
        DispatchQueue.main.async {
            self.connectedControllers.append(controller)
        }
    }

    @objc private func controllerDisconnected(_ notification: Notification) {
        guard let controller = notification.object as? GCController else { return }
        DispatchQueue.main.async {
            self.connectedControllers.removeAll { $0 === controller }
        }
    }

    private func setupController(_ controller: GCController) {
        guard let gamepad = controller.extendedGamepad else { return }

        // D-Pad
        gamepad.dpad.up.pressedChangedHandler    = { [weak self] _, _, pressed in self?.handle(.up,   pressed) }
        gamepad.dpad.down.pressedChangedHandler  = { [weak self] _, _, pressed in self?.handle(.down,  pressed) }
        gamepad.dpad.left.pressedChangedHandler  = { [weak self] _, _, pressed in self?.handle(.left,  pressed) }
        gamepad.dpad.right.pressedChangedHandler = { [weak self] _, _, pressed in self?.handle(.right, pressed) }

        // Face buttons (ABXY)
        gamepad.buttonA.pressedChangedHandler = { [weak self] _, _, pressed in self?.handle(.a, pressed) }
        gamepad.buttonB.pressedChangedHandler = { [weak self] _, _, pressed in self?.handle(.b, pressed) }
        gamepad.buttonX.pressedChangedHandler = { [weak self] _, _, pressed in self?.handle(.y, pressed) } // NDS Y
        gamepad.buttonY.pressedChangedHandler = { [weak self] _, _, pressed in self?.handle(.x, pressed) } // NDS X

        // Shoulders
        gamepad.leftShoulder.pressedChangedHandler  = { [weak self] _, _, pressed in self?.handle(.l, pressed) }
        gamepad.rightShoulder.pressedChangedHandler = { [weak self] _, _, pressed in self?.handle(.r, pressed) }

        // Start/Select (Menu → Start, Options → Select)
        gamepad.buttonMenu.pressedChangedHandler = { [weak self] _, _, pressed in self?.handle(.start,  pressed) }
        gamepad.buttonOptions?.pressedChangedHandler = { [weak self] _, _, pressed in self?.handle(.select, pressed) }

        // Left stick as D-Pad alternative
        gamepad.leftThumbstick.valueChangedHandler = { [weak self] _, x, y in
            guard let self else { return }
            self.handle(.up,    y > 0.5)
            self.handle(.down,  y < -0.5)
            self.handle(.left,  x < -0.5)
            self.handle(.right, x > 0.5)
        }

        // L2/R2 as L/R as well (if triggers available)
        gamepad.leftTrigger.pressedChangedHandler  = { [weak self] _, _, pressed in self?.handle(.l, pressed) }
        gamepad.rightTrigger.pressedChangedHandler = { [weak self] _, _, pressed in self?.handle(.r, pressed) }
    }

    private func handle(_ button: NDSButton, _ pressed: Bool) {
        guard let state = emulatorState else { return }
        if pressed {
            state.pressButton(button)
        } else {
            state.releaseButton(button)
        }
    }
}

// MARK: - Fast Forward Support

extension EmulatorState {
    func toggleFastForward() {
        emulator.speedMultiplier = emulator.speedMultiplier > 1.5 ? 1.0 : 3.0
    }
}
