#include "../../../include/trainer/game/LocalPlayer.hpp"

namespace trainer {
namespace game {

Vec3 LocalPlayer::GetPosition() const
{
    return Vec3(
        Read<float>(offsets::player::POSITION_X),
        Read<float>(offsets::player::POSITION_Y),
        Read<float>(offsets::player::POSITION_Z)
    );
}

int LocalPlayer::GetHealth() const
{
    return Read<int>(offsets::player::HEALTH);
}

void LocalPlayer::SetHealth(int value)
{
    Write<int>(offsets::player::HEALTH, value);
}

int LocalPlayer::GetArmor() const
{
    return Read<int>(offsets::player::ARMOR);
}

void LocalPlayer::SetArmor(int value)
{
    Write<int>(offsets::player::ARMOR, value);
}

} // namespace game
} // namespace trainer

