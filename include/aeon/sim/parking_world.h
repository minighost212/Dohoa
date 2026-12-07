#pragma once

// ============================================================================
//  parking_world.h - simulation model for a single basement level.
//  Each ParkingWorld instance owns its own cars, motorbike demonstration bays,
//  barriers and floor geometry. B1 and B2 are kept as separate worlds.
// ============================================================================

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <random>
#include <vector>

#include <glm/glm.hpp>

#include "aeon/core/aeon_layout.h"
#include "aeon/models/vehicle_catalog.h"

// Player driving request, produced by the application layer.
struct ManualControl {
    float throttle = 0.0f; // +1 = forward, -1 = reverse.
    float steer = 0.0f;    // +1 = left, -1 = right.
};

// Purely cosmetic front-wheel steering.
inline constexpr float WHEEL_STEER_MAX_RAD = 0.50f;
inline constexpr float WHEEL_STEER_RESPONSE = 8.0f;

// [ASSUMED] Purely cosmetic body-yaw smoothing.
inline constexpr float BODY_YAW_RESPONSE = 7.0f;

inline float steeringApproach(float current, float target, float dt) {
    const float k = std::min(1.0f, WHEEL_STEER_RESPONSE * dt);
    return current + (target - current) * k;
}

// One marked car space with its reservation / occupancy state.
class ParkingSlot {
public:
    enum class State { Free, Reserved, Occupied };

    ParkingSlot(const glm::vec3& center, float aisleZ, int rowSide, float facingAisleYaw)
        : center_(center), aisleZ_(aisleZ), rowSide_(rowSide), facingAisleYaw_(facingAisleYaw) {}

    const glm::vec3& center() const { return center_; }
    float aisleZ() const { return aisleZ_; }
    int rowSide() const { return rowSide_; }
    float facingAisleYaw() const { return facingAisleYaw_; }
    State state() const { return state_; }
    int vehicleId() const { return vehicleId_; }

    void reserve(int vehicleId) { state_ = State::Reserved; vehicleId_ = vehicleId; }
    void occupy(int vehicleId) { state_ = State::Occupied; vehicleId_ = vehicleId; }
    void reset() { state_ = State::Free; vehicleId_ = -1; }

private:
    glm::vec3 center_{0.0f};
    float aisleZ_ = 0.0f;
    int rowSide_ = 0;
    float facingAisleYaw_ = 0.0f;
    State state_ = State::Free;
    int vehicleId_ = -1;
};

#ifdef AEON_PARKING_WORLD_TEST_ACCESS
struct ParkingWorldTestAccess;
#endif

// One simulated car following the store / park / leave state machine.
class Vehicle {
public:
    enum class Phase {
        EnteringRamp, EntryGateWait, ToEntryConnector, ToTargetAisle, ToBayApproach,
        ToBayStaging, ReversingIntoBay, Parked, LeavingBay, AligningOutboundLane, ToExitConnector,
        ToExitLane, ExitGateApproach, ExitPaymentWait, ExitingRamp
    };

    Vehicle(int id, const glm::vec3& spawnPosition, int slotIndex)
        : id_(id), position_(spawnPosition), slotIndex_(slotIndex) {}

    int id() const { return id_; }
    const glm::vec3& position() const { return position_; }
    float yaw() const { return yaw_; }
    int slotIndex() const { return slotIndex_; }
    Phase phase() const { return phase_; }
    float parkedSeconds() const { return parkedSeconds_; }
    bool isActive() const { return active_; }
    vehicle_models::Model model() const { return model_; }
    float wheelRoll() const { return wheelRoll_; }
    float steerAngle() const { return steer_; }
    float displayYaw() const { return displayYaw_; }

private:
    friend class ParkingWorld;
#ifdef AEON_PARKING_WORLD_TEST_ACCESS
    friend struct ParkingWorldTestAccess;
#endif

    vehicle_models::Model model_ = vehicle_models::Model::ToyotaVios;
    int id_ = -1;
    glm::vec3 position_{0.0f};
    float yaw_ = 0.0f;
    float displayYaw_ = 0.0f;
    float wheelRoll_ = 0.0f;
    float steer_ = 0.0f;
    int slotIndex_ = -1;
    Phase phase_ = Phase::EnteringRamp;
    float phaseTimer_ = 0.0f;
    float parkedSeconds_ = 0.0f;
    bool active_ = true;
    bool departureManeuverStarted_ = false;
    bool exitMergeStarted_ = false;
    bool entryConnectorStarted_ = false;
    bool connectorQueueWait_ = false;
    bool rampQueueWait_ = false;
    float parkingManeuverProgress_ = 0.0f;
};

struct ParkedMotorbike {
    enum class Phase { Parked, AligningToBay, EnteringBay, LeavingBay, ReturningToAccess, Removed };
    glm::vec3 position{0.0f};
    float yaw = 0.0f;
    int slotIndex = -1;
    Phase phase = Phase::Parked;
    float dwellTimer = 0.0f;
};

// Simple two-shaft elevator controller (shared across B1/B2 views).
class ElevatorSystem {
public:
    enum class Phase {
        Idle,
        DoorsClosing,
        Moving,
        DoorsOpening,
        Dwelling
    };

    ElevatorSystem();

    void update(float dt);
    void callToFloor(int floor);

    float cabinY() const { return cabinY_; }
    float doorOpenAmount() const { return doorOpenAmount_; }
    int currentFloor() const { return currentFloor_; }
    int targetFloor() const { return targetFloor_; }
    Phase phase() const { return phase_; }
    const char* phaseName() const;

private:
    float cabinY_ = 0.0f;
    float doorOpenAmount_ = 0.0f;
    int currentFloor_ = AeonLayout::ELEVATOR_FLOOR_B1;
    int targetFloor_ = AeonLayout::ELEVATOR_FLOOR_B1;
    Phase phase_ = Phase::Idle;
    float phaseTimer_ = 0.0f;
};

class ParkingWorld {
public:
    explicit ParkingWorld(float floorY = AeonLayout::FLOOR_HEIGHT_B1_M,
                          int floorIndex = AeonLayout::FLOOR_INDEX_B1,
                          std::uint32_t randomSeed = std::random_device{}())
        : floorY_(floorY),
          upperFloorY_(floorIndex == AeonLayout::FLOOR_INDEX_B2
              ? AeonLayout::B2_UPPER_LEVEL_Y_M : AeonLayout::GROUND_LEVEL_Y_M),
          floorIndex_(floorIndex),
          playerPosition_(AeonLayout::ZONE_MAX_X_M - AeonLayout::PERIMETER_LANE_W_M * AeonLayout::GEOMETRY_HALF_RATIO,
                          floorY,
                          AeonLayout::ZONE_MAX_Z_M - AeonLayout::PERIMETER_LANE_W_M * AeonLayout::GEOMETRY_HALF_RATIO),
          randomEngine_(randomSeed) {}

    void initialise();
    void update(float dt);
    void updateSpawning(float dt);

    bool spawnVehicle();
    void spawnNow();
    bool spawnMotorbike();
    bool spawnMotorbikeTraffic();
    bool removeLastMotorbike();
    void toggleAutoMotorbikeSpawn() { autoMotorbikeSpawn_ = !autoMotorbikeSpawn_; }
    bool autoMotorbikeSpawn() const { return autoMotorbikeSpawn_; }
    int movingMotorbikeCount() const;
    void toggleAutoSpawn() { autoSpawn_ = !autoSpawn_; }
    bool autoSpawn() const { return autoSpawn_; }

    void toggleManualMode() { manualMode_ = !manualMode_; }
    bool manualMode() const { return manualMode_; }
    void updateManualCar(const ManualControl& control, float dt);

    const std::vector<ParkingSlot>& slots() const { return slots_; }
    const std::vector<Vehicle>& vehicles() const { return traffic_; }
    const std::vector<glm::vec3>& columns() const { return columns_; }
    const std::vector<ParkedMotorbike>& motorbikes() const { return motorbikes_; }
    const std::vector<glm::vec3>& motorbikeSlots() const { return motorbikeSlotCenters_; }
    float floorY() const { return floorY_; }
    float upperFloorY() const { return upperFloorY_; }
    int floorIndex() const { return floorIndex_; }
    bool hasTrafficCollisions() const;
    bool hasColumnCollisions() const;

    int carCount() const { return static_cast<int>(traffic_.size()); }
    int motorbikeCount() const { return static_cast<int>(motorbikes_.size()); }
    int freeMotorbikeSlotCount() const;
    int freeSlotCount() const;
    int reservedSlotCount() const;
    int occupiedSlotCount() const;
    int paymentQueueCount() const;

    float entryBarrierOpenTimer() const { return entryBarrierTimer_; }
    float exitBarrierOpenTimer() const { return exitBarrierTimer_; }

    const glm::vec3& playerPosition() const { return playerPosition_; }
    float playerYaw() const { return playerYaw_; }
    float playerWheelRoll() const { return playerWheelRoll_; }
    float playerSteer() const { return playerSteer_; }

private:
#ifdef AEON_PARKING_WORLD_TEST_ACCESS
    friend struct ParkingWorldTestAccess;
#endif

    void updateVehicle(Vehicle& vehicle, float dt);
    void updateMotorbikes(float dt);
    void releaseSlot(const Vehicle& vehicle);
    bool rotateToward(Vehicle& vehicle, float targetYaw, float dt);
    bool moveAlongBezier(Vehicle& vehicle, const glm::vec3& start,
                         const glm::vec3& control1, const glm::vec3& control2,
                         const glm::vec3& end, float speed, float dt, bool reverse,
                         float& progress);
    bool alignYawToward(Vehicle& vehicle, float targetYaw, float travelled, float dt);
    bool moveMotorbikeToward(ParkedMotorbike& bike, const glm::vec3& target, float dt);
    bool moveToward(Vehicle& vehicle, const glm::vec3& target, float speed, float dt,
                    bool reverse = false, bool followRamp = false);
    bool isBlockedByTraffic(int ignoreVehicleId, const glm::vec3& candidate, float yaw) const;
    bool isBlockedByStaticObjects(const glm::vec3& candidate, float yaw) const;
    bool hasInboundManeuverOnAisle(const Vehicle& departing) const;
    bool hasActiveDepartureOnAisle(const Vehicle& departing) const;
    bool hasActiveExitMerge(const Vehicle& merging) const;
    bool hasActiveEntryConnector(const Vehicle& crossing) const;
    bool hasActiveDepartureAtConnector(const Vehicle& crossing) const;
    bool overlapsFootprints(const glm::vec3& aPosition, float aYaw,
                            const glm::vec3& bPosition, float bYaw) const;
    static void vehicleHalfExtents(float yaw, float& halfX, float& halfZ);
    int findFreeSlot() const;

    static constexpr float AUTO_TURN_RATE_RAD_S = 2.0f;
    static constexpr float ROTATION_COLLISION_SUBSTEP_RAD = 0.05f;
    static constexpr float OUTBOUND_YAW_TOLERANCE_RAD = 0.01f;
    static constexpr float PARKING_REVERSE_LEAD_IN_M = 3.8f;
    static constexpr float PARKING_REVERSE_STAGE_OPP_M = 1.0f;
    static constexpr float PARKING_DEPARTURE_LEAD_IN_M = 3.2f;
    static constexpr float PARKING_TURN_HANDLE_M = 3.0f;
    static constexpr float PARKING_TURN_ENTRY_HANDLE_M = 3.8f;
    static constexpr float PARKING_DEPARTURE_TURN_HANDLE_M = 3.8f;
    static constexpr float PARKING_DEPARTURE_EXIT_HANDLE_M = 2.8f;
    static constexpr float PARKING_CURVE_COLLISION_STEP_M = 0.20f;
    static constexpr float EXIT_LANE_CLEARANCE_X_M =
        AeonLayout::CAR_LENGTH_M + 2.0f * AeonLayout::VEHICLE_SAFETY_GAP_M;

    std::vector<ParkingSlot> slots_;
    std::vector<Vehicle> traffic_;
    std::vector<glm::vec3> columns_;
    std::vector<glm::vec3> motorbikeSlotCenters_;
    std::vector<bool> motorbikeSlotOccupied_;
    std::vector<ParkedMotorbike> motorbikes_;
    float floorY_ = AeonLayout::FLOOR_HEIGHT_B1_M;
    float upperFloorY_ = AeonLayout::GROUND_LEVEL_Y_M;
    int floorIndex_ = AeonLayout::FLOOR_INDEX_B1;

    int nextVehicleId_ = 1;
    float entryBarrierTimer_ = 0.0f;
    float exitBarrierTimer_ = 0.0f;
    bool autoSpawn_ = true;
    float spawnTimer_ = 0.0f;
    float motorbikeSpawnTimer_ = 0.0f;
    bool autoMotorbikeSpawn_ = true;

    bool manualMode_ = false;
    glm::vec3 playerPosition_{0.0f};
    float playerYaw_ = AeonLayout::PI;
    float playerWheelRoll_ = 0.0f;
    float playerSteer_ = 0.0f;

    std::mt19937 randomEngine_;
    std::uniform_real_distribution<float> dwellDistribution_{
        AeonLayout::PARKING_DWELL_MIN_SECONDS, AeonLayout::PARKING_DWELL_MAX_SECONDS};
    std::uniform_real_distribution<float> motorbikeDwellDistribution_{
        AeonLayout::BIKE_AI_DWELL_MIN_S, AeonLayout::BIKE_AI_DWELL_MAX_S};
};
