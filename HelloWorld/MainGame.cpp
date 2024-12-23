#define PLAY_IMPLEMENTATION
#define PLAY_USING_GAMEOBJECT_MANAGER
#include "Play.h"

//int DISPLAY_WIDTH = 640;
int DISPLAY_WIDTH = 288;
//int DISPLAY_HEIGHT = 360;
int DISPLAY_HEIGHT = 224;
int DISPLAY_SCALE = 2;

//int taizo_id = Play::CreateGameObject(type_player, Point2D(DISPLAY_WIDTH / 2, DISPLAY_HEIGHT / 2), 8, "taizoWalkRight2");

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

void UpdateTaizo() {
	GameObject& taizo = Play::GetGameObjectByType(TYPE_PLAYER);



	int walkState1 =
		(Play::KeyDown('W')) ? Play::GetSpriteId("taizoWalkUp1") :
		(Play::KeyDown('S')) ? Play::GetSpriteId("taizoWalkDown1") :
		(Play::KeyDown('A')) ? Play::GetSpriteId("taizoWalkLeft1") :
		(Play::KeyDown('D')) ? Play::GetSpriteId("taizoWalkRight1") : -1;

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

	/*if (Play::KeyDown('W')) {
		int walkState1 = Play::GetSpriteId("taizoWalkUp1");
		int walkState2 = Play::GetSpriteId("taizoWalkUp2");
		if (taizo.spriteId == walkState1 || taizo.spriteId == walkState2) {
			if (taizo_GameState.timer >= 1) {
				taizo.spriteId = (taizo.spriteId == walkState1) ? walkState2 : walkState1;
				taizo_GameState.timer = 0;
			}
		}
		else taizo.spriteId = Play::GetSpriteId("taizoWalkUp1");
		//taizo.pos = { taizo.pos.x, taizo.pos.y - 1 };
		taizo.velocity += { 0, -1 };
	}
	else if (Play::KeyDown('S')) {
		int walkState1 = Play::GetSpriteId("taizoWalkDown1");
		int walkState2 = Play::GetSpriteId("taizoWalkDown2");
		if (taizo.spriteId == walkState1 || taizo.spriteId == walkState2) {
			if (taizo_GameState.timer >= 1) {
				taizo.spriteId = (taizo.spriteId == walkState1) ? walkState2 : walkState1;
				taizo_GameState.timer = 0;
			}
		}
		else taizo.spriteId = Play::GetSpriteId("taizoWalkDown1");
		//taizo.pos = { taizo.pos.x, taizo.pos.y + 1 };
		taizo.velocity += { 0, 1 };
	}
	else if (Play::KeyDown('A')) {
		int walkState1 = Play::GetSpriteId("taizoWalkLeft1");
		int walkState2 = Play::GetSpriteId("taizoWalkLeft2");
		if (taizo.spriteId == walkState1 || taizo.spriteId == walkState2) {
			if (taizo_GameState.timer >= 1) {
				taizo.spriteId = (taizo.spriteId == walkState1) ? walkState2 : walkState1;
				taizo_GameState.timer = 0;
			}
		}
		else taizo.spriteId = Play::GetSpriteId("taizoWalkLeft1");
		//taizo.pos = { taizo.pos.x - 1, taizo.pos.y };
		taizo.velocity += { -1, 0 };
	}
	else if (Play::KeyDown('D')) {
		int walkState1 = Play::GetSpriteId("taizoWalkRight1");
		int walkState2 = Play::GetSpriteId("taizoWalkRight2");
		if (taizo.spriteId == walkState1 || taizo.spriteId == walkState2) {
			if (taizo_GameState.timer >= 1) {
				taizo.spriteId = (taizo.spriteId == walkState1) ? walkState2 : walkState1;
				taizo_GameState.timer = 0;
			}
		}
		else taizo.spriteId = Play::GetSpriteId("taizoWalkRight1");
		//taizo.pos = { taizo.pos.x + 1, taizo.pos.y };
		taizo.velocity += { 1, 0 };
	}*/
	Play::UpdateGameObject(taizo);
	taizo.pos = (Play::IsLeavingDisplayArea(taizo)) ? taizo.oldPos : taizo.pos;
	taizo.velocity = { 0, 0 };
	Play::DrawObject(taizo);
}

// The entry point for a PlayBuffer program
void MainGameEntry( PLAY_IGNORE_COMMAND_LINE )
{
	Play::CreateManager( DISPLAY_WIDTH, DISPLAY_HEIGHT, DISPLAY_SCALE );
	Play::CreateGameObject(TYPE_PLAYER, Point2D(DISPLAY_WIDTH / 2, DISPLAY_HEIGHT / 2), 8, "taizoWalkRight1");
}

// Called by PlayBuffer every frame (60 times a second!)
bool MainGameUpdate( float elapsedTime )
{
	if (taizo_GameState.updateTimer) taizo_GameState.timer += elapsedTime;
	Play::ClearDrawingBuffer( Play::cBlack );
	//Play::DrawDebugText( { DISPLAY_WIDTH / 2, DISPLAY_HEIGHT / 2 }, "Hello World!" );
	//Play::DrawObject()
	UpdateTaizo();
	Play::PresentDrawingBuffer();
	return Play::KeyDown( VK_ESCAPE );
}

// Gets called once when the player quits the game 
int MainGameExit( void )
{
	Play::DestroyManager();
	return PLAY_OK;
}


