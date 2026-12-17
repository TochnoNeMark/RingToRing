#pragma once

class ACharacter;
class UWorld;

/** Stop combat until level travel, leaving the player and camera on the world clock. */
void FreezeCombat(UWorld& World, ACharacter& Player, bool bVictory);
