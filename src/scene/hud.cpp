#include "aeon/scene/hud.h"

#include <glm/gtc/matrix_transform.hpp>

#include <algorithm>

void Hud::render(const ParkingWorld& world, bool exteriorVisible, int width, int height,
                 const ElevatorSystem& elevator, const Camera& camera) {
    int parkedCount = 0;
    int longestParkedSeconds = 0;
    for (const auto& vehicle : world.vehicles()) {
        if (vehicle.phase() == Vehicle::Phase::Parked) {
            ++parkedCount;
            longestParkedSeconds = std::max(longestParkedSeconds,
                                            static_cast<int>(vehicle.parkedSeconds()));
        }
    }

    renderer_.setViewProjection(glm::ortho(0.0f, static_cast<float>(width), 0.0f,
                                           static_cast<float>(height), AeonLayout::HUD_ORTHO_NEAR_CLIP,
                                           AeonLayout::HUD_ORTHO_FAR_CLIP));

    const float panelX = AeonLayout::HUD_MARGIN_PX;
    const float panelWidth = exteriorVisible ? AeonLayout::HUD_EXTERIOR_WIDTH_PX : AeonLayout::HUD_WIDTH_PX;
    const float panelHeight = exteriorVisible ? AeonLayout::HUD_EXTERIOR_HEIGHT_PX : AeonLayout::HUD_PANEL_HEIGHT_WITH_EXTENSIONS_PX;
    const float panelY =
        static_cast<float>(height) - panelHeight - AeonLayout::HUD_MARGIN_PX;
    drawRectangle(panelX, panelY, panelWidth, panelHeight,
                  glm::vec3(0.045f, 0.065f, 0.085f));
    drawRectangle(panelX, panelY + panelHeight - AeonLayout::HUD_BAR_HEIGHT_PX,
                  panelWidth, AeonLayout::HUD_BAR_HEIGHT_PX,
                  glm::vec3(0.10f, 0.34f, 0.48f));

    const glm::vec3 white(0.92f, 0.95f, 0.97f);
    const glm::vec3 green(0.32f, 0.88f, 0.52f);
    const glm::vec3 cyan(0.30f, 0.85f, 0.95f);
    const glm::vec3 amber(0.98f, 0.72f, 0.28f);
    const glm::vec3 red(0.96f, 0.40f, 0.34f);
    const float textSize = AeonLayout::HUD_TEXT_PIXEL_SIZE;
    const float lineStep = AeonLayout::HUD_LINE_STEP_PX;
    const auto line = [&](const std::string& text, int index, const glm::vec3& color) {
        drawText(text, panelX + AeonLayout::HUD_TEXT_OFFSET_X_PX,
                 panelY + panelHeight - AeonLayout::HUD_PANEL_LINE_BOTTOM_PADDING_PX -
                     static_cast<float>(index) * lineStep,
                 textSize, color);
    };

    if (exteriorVisible) {
        line("AEON MALL DA NANG", 0, white);
        line("TTC PLAZA - THANH KHE", 1, white);
        line("4 PODIUM + 14 TOWER FLOORS", 2, white);
        line("EXTERIOR MASSING - ASSUMED", 3, amber);
        line("V TOGGLE EXTERIOR / B1", 4, white);
        return;
    }

    const std::string floorLabel = world.floorIndex() == AeonLayout::FLOOR_INDEX_B2
        ? "B2 LEVEL -7.0M ASSUMED" : "B1 LEVEL -3.5M ASSUMED";
    line(world.floorIndex() == AeonLayout::FLOOR_INDEX_B2
             ? "AEON PARKING - B2" : "AEON PARKING - B1", 0, white);
    line("ZONE A SAMPLE 62 / APPROX 430 TOTAL", 1, white);
    line("CARS " + std::to_string(world.carCount() + (world.manualMode() ? 1 : 0)), 2, white);
    line("CAR FREE " + std::to_string(world.freeSlotCount()), 3, green);
    line("CAR RESERVED " + std::to_string(world.reservedSlotCount()), 4, amber);
    line("CAR OCCUPIED " + std::to_string(world.occupiedSlotCount()), 5, red);
    line("MOTORBIKES " + std::to_string(world.motorbikeCount()) + "/" +
             std::to_string(AeonLayout::TOTAL_ZONE_A_BIKE_SLOTS) + " FREE " +
             std::to_string(world.freeMotorbikeSlotCount()), 6, white);
    line("PARKED " + std::to_string(parkedCount) + "  TIME " +
             std::to_string(longestParkedSeconds) + "S", 7, white);
    line(world.manualMode() ? "MODE AUTO PLUS MANUAL" : "MODE AUTO", 8, white);
    line("PAYMENT QUEUE " + std::to_string(world.paymentQueueCount()), 9, white);
    line(world.freeSlotCount() == 0 ? "CAR STATUS FULL" :
             (world.autoSpawn() ? "SPAWN ON" : "SPAWN OFF"),
         10, world.freeSlotCount() == 0 ? red : white);
    {
        const char* floorNames[] = {"G", "B1", "B2"};
        std::string liftLine = "LIFT ";
        liftLine += floorNames[elevator.currentFloor()];
        liftLine += " ";
        liftLine += elevator.phaseName();
        if (elevator.phase() == ElevatorSystem::Phase::Moving) {
            liftLine += " -> ";
            liftLine += floorNames[elevator.targetFloor()];
        }
        line(liftLine, 11, white);
    }
    line(floorLabel, 12, white);

    line(std::string("VIEW: ") + camera.currentModeName(), 13, cyan);
    line(std::string("CTRL: ") + camera.currentModeHint(), 14, amber);
    line("C: GOC NHIN  U: TRAN HAM  K/3: CCTV  T: MAP 2D  I: AN BANG  L: LUOI", 15, green);
    line("1 B1  2 B2  V NGOAI THAT  B/X XE MAY  M LAI XE", 16, white);
}

void Hud::drawRectangle(float x, float y, float width, float height, const glm::vec3& color) {
    renderer_.drawBox(glm::vec3(x + width * AeonLayout::GEOMETRY_HALF_RATIO, y, 0.0f),
                      glm::vec3(width, height, AeonLayout::HUD_RECT_DEPTH_M), color);
}

void Hud::drawText(const std::string& value, float x, float y, float pixelSize,
                   const glm::vec3& color) {
    float cursorX = x;
    for (const char character : value) {
        const auto rows = glyphRows(character);
        for (int row = 0; row < AeonLayout::BITMAP_GLYPH_HEIGHT_CELLS; ++row) {
            for (int column = 0; column < AeonLayout::BITMAP_GLYPH_WIDTH_CELLS; ++column) {
                if (rows[static_cast<std::size_t>(row)][column] != '1') continue;
                const float pixelX = cursorX + static_cast<float>(column) * pixelSize;
                const float pixelY = y + static_cast<float>(AeonLayout::BITMAP_GLYPH_LAST_ROW_INDEX - row) * pixelSize;
                drawRectangle(pixelX, pixelY, pixelSize * AeonLayout::HUD_GLYPH_PIXEL_FILL_RATIO,
                              pixelSize * AeonLayout::HUD_GLYPH_PIXEL_FILL_RATIO, color);
            }
        }
        cursorX += pixelSize * static_cast<float>(AeonLayout::BITMAP_GLYPH_ADVANCE_CELLS);
    }
}

std::array<const char*, AeonLayout::BITMAP_GLYPH_HEIGHT_CELLS> Hud::glyphRows(char character) {
    switch (character) {
    case 'A': return {"01110", "10001", "10001", "11111", "10001", "10001", "10001"};
    case 'B': return {"11110", "10001", "10001", "11110", "10001", "10001", "11110"};
    case 'C': return {"01111", "10000", "10000", "10000", "10000", "10000", "01111"};
    case 'D': return {"11110", "10001", "10001", "10001", "10001", "10001", "11110"};
    case 'E': return {"11111", "10000", "10000", "11110", "10000", "10000", "11111"};
    case 'F': return {"11111", "10000", "10000", "11110", "10000", "10000", "10000"};
    case 'G': return {"01111", "10000", "10000", "10111", "10001", "10001", "01111"};
    case 'H': return {"10001", "10001", "10001", "11111", "10001", "10001", "10001"};
    case 'I': return {"11111", "00100", "00100", "00100", "00100", "00100", "11111"};
    case 'J': return {"00111", "00010", "00010", "00010", "10010", "10010", "01100"};
    case 'K': return {"10001", "10010", "10100", "11000", "10100", "10010", "10001"};
    case 'L': return {"10000", "10000", "10000", "10000", "10000", "10000", "11111"};
    case 'M': return {"10001", "11011", "10101", "10101", "10001", "10001", "10001"};
    case 'N': return {"10001", "11001", "10101", "10011", "10001", "10001", "10001"};
    case 'O': return {"01110", "10001", "10001", "10001", "10001", "10001", "01110"};
    case 'P': return {"11110", "10001", "10001", "11110", "10000", "10000", "10000"};
    case 'Q': return {"01110", "10001", "10001", "10001", "10101", "10010", "01101"};
    case 'R': return {"11110", "10001", "10001", "11110", "10100", "10010", "10001"};
    case 'S': return {"01111", "10000", "10000", "01110", "00001", "00001", "11110"};
    case 'T': return {"11111", "00100", "00100", "00100", "00100", "00100", "00100"};
    case 'U': return {"10001", "10001", "10001", "10001", "10001", "10001", "01110"};
    case 'V': return {"10001", "10001", "10001", "10001", "10001", "01010", "00100"};
    case 'W': return {"10001", "10001", "10001", "10101", "10101", "10101", "01010"};
    case 'X': return {"10001", "10001", "01010", "00100", "01010", "10001", "10001"};
    case 'Y': return {"10001", "10001", "01010", "00100", "00100", "00100", "00100"};
    case 'Z': return {"11111", "00001", "00010", "00100", "01000", "10000", "11111"};
    case '0': return {"01110", "10001", "10011", "10101", "11001", "10001", "01110"};
    case '1': return {"00100", "01100", "00100", "00100", "00100", "00100", "01110"};
    case '2': return {"01110", "10001", "00001", "00010", "00100", "01000", "11111"};
    case '3': return {"11110", "00001", "00001", "01110", "00001", "00001", "11110"};
    case '4': return {"00010", "00110", "01010", "10010", "11111", "00010", "00010"};
    case '5': return {"11111", "10000", "10000", "11110", "00001", "00001", "11110"};
    case '6': return {"01110", "10000", "10000", "11110", "10001", "10001", "01110"};
    case '7': return {"11111", "00001", "00010", "00100", "01000", "01000", "01000"};
    case '8': return {"01110", "10001", "10001", "01110", "10001", "10001", "01110"};
    case '9': return {"01110", "10001", "10001", "01111", "00001", "00001", "01110"};
    case '-': return {"00000", "00000", "00000", "11111", "00000", "00000", "00000"};
    case '.': return {"00000", "00000", "00000", "00000", "00000", "00110", "00110"};
    case '/': return {"00001", "00010", "00010", "00100", "01000", "01000", "10000"};
    default:  return {"00000", "00000", "00000", "00000", "00000", "00000", "00000"};
    }
}
