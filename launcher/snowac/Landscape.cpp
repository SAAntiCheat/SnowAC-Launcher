// SPDX-License-Identifier: GPL-3.0-only
#include "Landscape.h"
#include <QPainter>
#include <QRandomGenerator>
#include <cmath>

QPixmap flake()
{
    QPixmap pm(96, 96);
    pm.fill(Qt::transparent);
    QPainter p(&pm);
    p.setRenderHint(QPainter::Antialiasing);
    p.translate(48, 48);
    p.setPen(QPen(Qt::white, 6, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    for (int n = 0; n < 6; ++n) {
        p.rotate(60);
        p.drawLine(0, 12, 0, 42);
        p.drawPolyline(QPolygon{ { -11, 32 }, { 0, 23 }, { 11, 32 } });
        p.drawLine(0, 12, 10, 6);
    }
    return pm;
}

QPixmap landscape(QSize size, qreal scale)
{
    QPixmap pm(size * scale);
    pm.setDevicePixelRatio(scale);
    QPainter p(&pm);
    p.scale(size.width() / 1080., size.height() / 680.);
    p.setRenderHint(QPainter::Antialiasing);
    p.setPen(Qt::NoPen);
    QLinearGradient sky(100, 0, 400, 650);
    sky.setColorAt(0, QColor("#0a214a"));
    sky.setColorAt(.39, QColor("#255d9d"));
    sky.setColorAt(.72, QColor("#82c9f3"));
    sky.setColorAt(1, QColor("#e0f3fc"));
    p.fillRect(0, 0, 1080, 680, sky);
    QRadialGradient halo(834, 208, 455);
    halo.setColorAt(0, QColor("#deefff"));
    halo.setColorAt(.25, QColor(148, 217, 253, 185));
    halo.setColorAt(1, Qt::transparent);
    p.fillRect(0, 0, 1080, 680, halo);
    QRandomGenerator rng(438);
    for (int n = 0; n < 220; n++) {
        int x = rng.bounded(1080), y = rng.bounded(363);
        p.setBrush(QColor(244, 253, 255, rng.bounded(45, 178)));
        qreal r = rng.bounded(5) == 0 ? 1.35 : .7;
        p.drawEllipse(QPointF(x, y), r, r);
    }
    for (auto point : { QPoint(499, 170), QPoint(655, 226), QPoint(914, 116), QPoint(102, 110), QPoint(462, 300) }) {
        p.save();
        p.translate(point);
        p.setBrush(QColor("#c9efff"));
        p.drawPolygon(QPolygon{ { 0, -6 }, { 1, -1 }, { 5, 0 }, { 1, 1 }, { 0, 6 }, { -1, 1 }, { -5, 0 }, { -1, -1 } });
        p.restore();
    }
    p.setBrush(QColor(255, 255, 255, 232));
    p.drawEllipse(QPointF(825, 207), 55 * size.height() / size.width() * 1080 / 680., 55.);
    auto poly = [&](QColor color, QPolygon shape) {
        p.setBrush(color);
        p.drawPolygon(shape);
    };
    poly(QColor(232, 248, 255, 84), { { 690, 231 }, { 797, 223 }, { 927, 221 }, { 1080, 208 }, { 1080, 223 }, { 812, 233 } });
    poly(QColor(232, 248, 255, 105), { { 520, 277 }, { 699, 254 }, { 868, 255 }, { 940, 250 }, { 830, 265 }, { 623, 268 } });
    poly(QColor(240, 250, 255, 68), { { 346, 341 }, { 535, 311 }, { 671, 299 }, { 576, 319 } });
    // Layered ridgelines, with the moonlit face on the right of each summit.
    poly("#b4dcf4", { { 225, 495 },
                      { 490, 366 },
                      { 543, 370 },
                      { 597, 315 },
                      { 633, 333 },
                      { 669, 298 },
                      { 765, 362 },
                      { 889, 285 },
                      { 917, 288 },
                      { 985, 234 },
                      { 1080, 268 },
                      { 1080, 680 },
                      { 225, 680 } });
    poly("#ecf9ff", { { 879, 306 },
                      { 985, 234 },
                      { 1080, 268 },
                      { 1080, 307 },
                      { 1020, 266 },
                      { 1034, 295 },
                      { 971, 254 },
                      { 952, 278 },
                      { 945, 269 } });
    poly("#699bcb", { { 347, 514 },
                      { 496, 401 },
                      { 546, 392 },
                      { 620, 330 },
                      { 646, 339 },
                      { 742, 239 },
                      { 776, 281 },
                      { 805, 294 },
                      { 877, 356 },
                      { 1080, 423 },
                      { 1080, 680 },
                      { 347, 680 } });
    poly("#f3faff", { { 624, 365 },
                      { 705, 274 },
                      { 742, 239 },
                      { 776, 281 },
                      { 805, 294 },
                      { 895, 373 },
                      { 801, 333 },
                      { 779, 307 },
                      { 791, 339 },
                      { 760, 309 },
                      { 756, 330 },
                      { 727, 291 },
                      { 741, 274 },
                      { 708, 294 },
                      { 692, 320 },
                      { 685, 311 } });
    poly("#acd3ef", { { 742, 239 }, { 734, 278 }, { 697, 313 }, { 709, 310 }, { 639, 387 }, { 645, 364 }, { 708, 268 } });
    poly("#4675a9", { { 426, 491 },
                      { 524, 407 },
                      { 612, 372 },
                      { 594, 401 },
                      { 694, 333 },
                      { 671, 368 },
                      { 691, 357 },
                      { 732, 304 },
                      { 715, 354 },
                      { 736, 338 },
                      { 705, 394 },
                      { 807, 348 },
                      { 867, 385 },
                      { 985, 466 },
                      { 1030, 539 },
                      { 818, 534 } });
    poly("#d4ebfc", { { 457, 479 }, { 530, 426 }, { 626, 400 }, { 684, 372 }, { 639, 419 }, { 600, 430 }, { 548, 461 } });
    poly("#89b5dc", { { 600, 467 },
                      { 709, 388 },
                      { 771, 369 },
                      { 804, 330 },
                      { 850, 356 },
                      { 891, 350 },
                      { 1005, 263 },
                      { 1080, 288 },
                      { 1080, 522 } });
    poly("#e8f7ff", { { 787, 357 },
                      { 804, 330 },
                      { 850, 356 },
                      { 892, 348 },
                      { 1010, 262 },
                      { 1080, 288 },
                      { 1080, 305 },
                      { 1022, 283 },
                      { 973, 336 },
                      { 987, 301 },
                      { 900, 376 },
                      { 841, 376 },
                      { 821, 350 } });
    poly("#366396", { { 680, 470 }, { 831, 407 }, { 892, 403 }, { 968, 346 }, { 947, 378 }, { 1045, 310 }, { 1080, 329 }, { 1080, 552 } });
    auto pine = [&](int x, int y, int h, QColor c) {
        p.save();
        p.translate(x, y);
        p.scale(h / 110., h / 110.);
        p.setBrush(c);
        p.drawRect(-2, -17, 4, 18);
        for (int i = 0; i < 6; ++i) {
            const int w = 7 + i * 3, top = -110 + i * 14;
            p.drawPolygon(QPolygon{ { 0, top },
                                    { w, top + 32 },
                                    { w / 2, top + 30 },
                                    { w - 3, top + 34 },
                                    { 0, top + 31 },
                                    { 2 - w, top + 34 },
                                    { -w / 2, top + 28 },
                                    { -w, top + 32 } });
        }
        p.restore();
    };
    for (int layer = 0; layer < 4; layer++) {
        QColor ink[] = { "#477aab", "#305d8e", "#193e6a", "#0a2447" };
        for (int x = -8; x < 1090; x += 2 + layer) {
            int y = 485 + layer * 54 + 24 * sin(x * .01 + layer * 1.6) - std::abs(x - 530) * (.16 + .02 * layer);
            if (x < 460)
                y += 52;
            p.fillRect(x, y, 4 + layer, 680 - y, ink[layer]);
            if (!rng.bounded(3))
                pine(x, y + 4, rng.bounded(12, 38 + layer * 16), ink[layer]);
        }
    }
    for (int x : { 864, 905, 960, 1000, 1055, 1082 })
        pine(x, 605, rng.bounded(160, 322), QColor("#0a2447"));
    QLinearGradient shade(0, 0, 710, 0);
    shade.setColorAt(0, QColor(7, 26, 57, 148));
    shade.setColorAt(.52, QColor(15, 49, 91, 101));
    shade.setColorAt(1, Qt::transparent);
    p.fillRect(0, 0, 1080, 680, shade);
    for (int n = 0; n < 86; ++n) {
        int x = rng.bounded(1080), y = rng.bounded(355, 680);
        p.setBrush(QColor(228, 246, 255, rng.bounded(42, 152)));
        p.drawEllipse(QPointF(x, y), 1., 1.);
    }
    return pm;
}

#include <QPainterPath>
QPixmap brand()
{
    QPixmap pm(":/logo.png");
    if (pm.isNull())
        return flake();
    QPixmap result(144, 144);
    result.fill(Qt::transparent);
    QPainter p(&result);
    p.setRenderHints(QPainter::SmoothPixmapTransform | QPainter::Antialiasing);
    QPainterPath path;
    path.addRoundedRect(0, 0, 144, 144, 34, 34);
    p.setClipPath(path);
    p.drawPixmap(result.rect(), pm);
    return result;
}

QPixmap block(QString style)
{
    QPixmap pm(64, 64);
    pm.fill(Qt::transparent);
    QPainter p(&pm);
    p.setRenderHint(QPainter::Antialiasing);
    p.setPen(Qt::NoPen);
    bool grass = style == "grass", crystal = style == "crystal", ember = style == "ember";
    QColor top(grass ? "#98e669" : crystal ? "#83ffe7" : ember ? "#ffbc7a" : "#f8fdff");
    QColor side(grass ? "#af744d" : crystal ? "#1db8ae" : ember ? "#bb5139" : "#709acc");
    for (int i = 0; i < 2; i++) {
        p.save();
        if (i) {
            p.translate(64, 0);
            p.scale(-1, 1);
        }
        p.setTransform(QTransform(3.5, 1.625, 0, 3.5, 4, 17), true);
        for (int y = 0; y < 8; y++)
            for (int x = 0; x < 8; x++) {
                QColor c = (y < 2 || (y == 2 && x % 3 == 0)) ? top : side;
                p.fillRect(QRectF(x, y, 1.04, 1.04), c.darker((i ? 135 : 108) + ((x * 19 + y * 9 + x * y) % 20)));
            }
        p.restore();
    }
    p.setBrush(top);
    p.drawPolygon(QPolygon{ { 4, 17 }, { 32, 4 }, { 60, 17 }, { 32, 30 } });
    return pm;
}

// Integer-pixel layers keep the skyline and snow caps crisp at any window size.
QPixmap winter(QSize size, qreal scale)
{
    QPixmap pm(size * scale);
    pm.setDevicePixelRatio(scale);
    QPainter p(&pm);
    p.scale(size.width() / 320., size.height() / 200.);
    QLinearGradient sky(0, 0, 0, 184);
    sky.setColorAt(0, QColor("#070f27"));
    sky.setColorAt(.28, QColor("#193968"));
    sky.setColorAt(.49, QColor("#5079ac"));
    sky.setColorAt(.65, QColor("#f0b0a2"));
    sky.setColorAt(.83, QColor("#647da5"));
    sky.setColorAt(1, QColor("#142444"));
    p.fillRect(0, 0, 320, 200, sky);
    QRadialGradient glow(247, 100, 79);
    glow.setColorAt(0, QColor("#fff0bf"));
    glow.setColorAt(.35, QColor(253, 179, 136, 165));
    glow.setColorAt(1, Qt::transparent);
    p.fillRect(0, 0, 320, 200, glow);
    QRandomGenerator rng(7724);
    for (int i = 0; i < 185; i++) {
        int x = rng.bounded(320), y = rng.bounded(96);
        QColor c(208, 237, 255, rng.bounded(42, 211));
        p.fillRect(x, y, 1, 1, c);
        if (i % 21 == 1) {
            p.fillRect(x - 1, y, 3, 1, c);
            p.fillRect(x, y - 1, 1, 3, c);
        }
    }
    const int w = qRound(29 * size.height() * 1.6 / size.width());
    p.fillRect(247 - w / 2 - 2, 83, w + 4, 33, QColor(255, 239, 176, 55));
    p.fillRect(247 - w / 2, 85, w, 29, QColor("#fff6d4"));
    for (int i = 0; i < 30; ++i) {
        int x = rng.bounded(136, 340), y = rng.bounded(75, 118);
        if (x > 220 && x < 260 && y < 107)
            continue;
        p.fillRect(x, y, rng.bounded(6, 43), rng.bounded(1, 4), QColor(255, 217, 188, rng.bounded(35, 110)));
    }
    // Terraces in three valleys reflected in an alpine lake.
    for (int i = 0; i < 3; i++) {
        for (int x = 0; x < 320; x += 2) {
            int y = 122 + i * 9 - std::abs(245 - x) * .28 + 9 * std::sin((x + i * 28) * .066) + 4 * std::sin((x + i * 8) * .19) +
                    rng.bounded(3);
            y = qMax(y, 48);
            const QColor stone[] = { "#7186a8", "#435c88", "#233f68" };
            const QColor snow[] = { "#f3d7d1", "#a7c3de", "#7799bb" };
            p.fillRect(x, y, 2, 151 - y, stone[i]);
            p.fillRect(x, y, 2, 2 + rng.bounded(0, 4), snow[i]);
            if (y < 120 && rng.bounded(3) == 1)
                p.fillRect(x, y + 6, 2, rng.bounded(1, 12), stone[i].darker(114));
        }
    }
    QLinearGradient lake(0, 136, 0, 200);
    lake.setColorAt(0, QColor("#82a3c8"));
    lake.setColorAt(1, QColor("#0b1f3c"));
    p.fillRect(0, 136, 320, 64, lake);
    for (int i = 0; i < 380; i++) {
        int x = rng.bounded(320), y = rng.bounded(136, 180);
        p.fillRect(x, y, rng.bounded(1, 12), 1,
                   std::abs(x - 242) < rng.bounded(22) ? QColor(255, 207, 154, 134) : QColor(188, 224, 255, 64));
    }
    auto pine = [&](int x, int y, int h, QColor c) {
        p.fillRect(x - 1, y - h, 2, h, c);
        for (int i = 0; i < 5; i++) {
            int r = 1 + (h * (i + 1)) / 30, pos = y - h + i * h / 6;
            p.fillRect(x - r, pos + 2, 2 * r + 1, h / 7 + 1, c);
            p.fillRect(x - r + 1, pos, 2 * r - 1, 3, c);
            p.fillRect(x - r, pos + 2, r, 1, QColor(154, 197, 230, 132));
        }
    };
    for (int i = 0; i < 2; ++i) {
        QColor c = i ? QColor("#091d39") : QColor("#17365c");
        for (int x = 0; x < 320; x++) {
            int y = 176 + i * 13 - std::abs(218 - x) * .54 + 4 * std::sin(.09 * x);
            y = qMax(y, 95 + i * 13);
            p.fillRect(x, y, 1, 210 - y, c);
            if (x % 4 == 0)
                pine(x, y + 4, rng.bounded(9, 28), c);
        }
    }
    pine(295, 165, 65, QColor("#0c2240"));
    pine(308, 165, 88, QColor("#0a1f39"));
    pine(283, 169, 42, QColor("#0b2744"));
    QLinearGradient shade(80, 0, 259, 0);
    shade.setColorAt(0, QColor(6, 18, 39, 232));
    shade.setColorAt(.48, QColor(9, 27, 56, 172));
    shade.setColorAt(1, Qt::transparent);
    p.fillRect(0, 0, 320, 200, shade);
    QLinearGradient base(0, 120, 0, 200);
    base.setColorAt(0, Qt::transparent);
    base.setColorAt(1, QColor(6, 17, 37, 242));
    p.fillRect(0, 120, 320, 80, base);
    return pm;
}
