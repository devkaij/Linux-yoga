/*
    KWin - the KDE window manager
    This file is part of the KDE project.

    SPDX-License-Identifier: GPL-2.0-or-later

    Input for the anland backend. A single combined InputDevice (pointer +
    keyboard + touch) fed from the display daemon's data fd. Mirrors the single
    weston_seat that weston's backend-anland sets up.
*/
#pragma once

#include "core/inputbackend.h"
#include "core/inputdevice.h"
#include "anland_tablet.h"
#include "protocol.h"

#include <QHash>

namespace KWin
{

class AnlandBackend;

class AnlandInputDevice : public InputDevice
{
    Q_OBJECT

public:
    explicit AnlandInputDevice(QObject *parent = nullptr);

    QString name() const override;
    bool isEnabled() const override;
    void setEnabled(bool enabled) override;
    LEDs leds() const override;
    void setLeds(LEDs leds) override;

    bool isKeyboard() const override;
    bool isPointer() const override;
    bool isTouchpad() const override;
    bool isTouch() const override;
    bool isTabletTool() const override;
    bool isTabletPad() const override;
    bool isTabletModeSwitch() const override;
    bool isLidSwitch() const override;

    // Event injection helpers (called by AnlandBackend from the data-fd reader).
    void pointerMotionAbsolute(const QPointF &position);
    void pointerMotion(const QPointF &pos, const QPointF &delta, const QPointF &deltaUnaccel);

    /**
     * 2026-11-30 [纯相对指针通道] 只发相对位移，绝不发 pointerMotionAbsolute。
     *
     * 供「已捕获指针」的场景使用（外接鼠标/触控板、游戏锁指针）：客户端自己
     * 维护光标位置，KWin 不能再用绝对坐标把它钉回去，否则游戏里瞄准会瞬移，
     * 鼠标撞到屏幕边缘也会卡住。
     * 绝对通道 pointerMotion() 保留给手写笔 / 触屏 / 未捕获时的回退。
     */
    void pointerMotionRelative(const QPointF &delta, const QPointF &deltaUnaccel);
    void pointerButton(quint32 button, bool pressed);
    void pointerAxis(PointerAxis axis, qreal delta, qint32 deltaV120);
    void keyboardKey(quint32 keycode, bool pressed);
    void touchDown(qint32 id, const QPointF &position);
    void touchMotion(qint32 id, const QPointF &position);
    void touchUp(qint32 id);
    void touchFrame();
    void touchCancel();

    /* Native stylus: publishes one assembled tablet frame. The previous sample
     * carries the flag state before this frame so tip/proximity edges can be
     * derived exactly like libinput's tablet path. */
    void tabletFrame(const anland_tablet_sample &previous,
                     const anland_tablet_sample &sample,
                     const QPointF &position);

private:
    class TabletTool;
    TabletTool *tabletTool(const anland_tablet_sample &sample);

    QHash<quint32, TabletTool *> m_tabletTools;
    bool m_enabled = true;
};

class AnlandInputBackend : public InputBackend
{
    Q_OBJECT

public:
    explicit AnlandInputBackend(AnlandBackend *backend);

    void initialize() override;

private:
    AnlandBackend *m_backend;
};

} // namespace KWin
