#define PLAY_IMPLEMENTATION
#define PLAY_USING_GAMEOBJECT_MANAGER
#include "Play.h"

int DISPLAY_WIDTH = 256;
int DISPLAY_HEIGHT = 224;
int DISPLAY_SCALE = 2;

struct GameState {
	float timer = 0;
	int spriteId = 0;
	bool updateTimer = false;
};

struct Input {
	bool w = false;
	bool a = false;
	bool s = false;
	bool d = false;

	//int priorityKey = 0;
	char priorityKey = 0;
};

GameState taizo_GameState;
Input input;

enum goType {
	TYPE_NOONE = -1,
	TYPE_PLAYER
};

enum tiles {
	taizo, 
	pooka, fygar,
	dirt,
	carrot, turnip, mushroom, pickle, eggplant, pepper, tomato, garlic, watermelon, galaxian, pineapple
};

void GetInputs() {
	input.w = Play::KeyDown('W');
	input.a = Play::KeyDown('A');
	input.s = Play::KeyDown('S');
	input.d = Play::KeyDown('D');

	//in case multiple keys are down, the priority key will be read as the only key down
	input.priorityKey = (input.w) ? 'W' : (input.s) ? 'S' : (input.d) ? 'D' : (input.a) ? 'A' : 0;
}

void UpdateTaizo() {
	GameObject& taizo = Play::GetGameObjectByType(TYPE_PLAYER);
	
	int walkState1 = -1;

	switch (input.priorityKey) {
		case 'W':
			walkState1 = Play::GetSpriteId("taizoWalkUp1");
			taizo.velocity = { 0, -1 };
			break;
		case 'A':
			walkState1 = Play::GetSpriteId("taizoWalkLeft1");
			taizo.velocity = { -1, 0 };
			break;
		case 'S':
			walkState1 = Play::GetSpriteId("taizoWalkDown1");
			taizo.velocity = { 0, 1 };
			break;
		case 'D':
			walkState1 = Play::GetSpriteId("taizoWalkRight1");
			taizo.velocity = { 1, 0 };
			break;
	}

	int walkState2 = walkState1 + 1;

	//checks if taizo is already facing correct direction
	if (taizo.spriteId == walkState1 || taizo.spriteId == walkState2) {
		//subtracts two from timer if it is greater than 2
		taizo_GameState.timer -= (taizo_GameState.timer > 2) ? 2 : 0;
		//sets sprite to correct state depending on timer
		taizo.spriteId = (taizo_GameState.timer <= 1) ? walkState1 : walkState2;
	}
	//checks if any other movement key has been input
	else if (walkState1 != -1) {
		taizo.spriteId = walkState1;
		taizo_GameState.timer = 0;
	}

	//allows timer to update if movement was made
	taizo_GameState.updateTimer = (walkState1 != -1);

	Play::UpdateGameObject(taizo);
	taizo.pos = (Play::IsLeavingDisplayArea(taizo)) ? taizo.oldPos : taizo.pos;
	taizo.velocity = { 0, 0 };
	Play::DrawObject(taizo);
}

// The entry point for a PlayBuffer program
void MainGameEntry(PLAY_IGNORE_COMMAND_LINE) {
	Play::CreateManager( DISPLAY_WIDTH, DISPLAY_HEIGHT, DISPLAY_SCALE );
	Play::CreateGameObject(TYPE_PLAYER, Point2D(DISPLAY_WIDTH / 2, DISPLAY_HEIGHT / 2), 8, "taizoWalkRight1");
}

// Called by PlayBuffer every frame (60 times a second!)
bool MainGameUpdate(float elapsedTime) {
	if (taizo_GameState.updateTimer) taizo_GameState.timer += elapsedTime;
	Play::ClearDrawingBuffer( Play::cBlack );
	GetInputs();
	UpdateTaizo();
	Play::PresentDrawingBuffer();
	return Play::KeyDown( VK_ESCAPE );
}

// Gets called once when the player quits the game 
int MainGameExit(void) {
	Play::DestroyManager();
	return PLAY_OK;
}


