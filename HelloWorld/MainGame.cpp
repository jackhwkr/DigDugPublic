#define PLAY_IMPLEMENTATION
#define PLAY_USING_GAMEOBJECT_MANAGER
#include "Play.h"

int DISPLAY_WIDTH = 640;
int DISPLAY_HEIGHT = 360;
int DISPLAY_SCALE = 2;

void UpdateCoin();

enum gameObjectType {
	TYPE_NOONE = -1,
	TYPE_COIN,
};

// The entry point for a PlayBuffer program
void MainGameEntry( PLAY_IGNORE_COMMAND_LINE )
{
	Play::CreateManager( DISPLAY_WIDTH, DISPLAY_HEIGHT, DISPLAY_SCALE );
	Play::CreateGameObject(TYPE_COIN, { 200, 200 }, 50, "coin");
}

// Called by PlayBuffer every frame (60 times a second!)
bool MainGameUpdate( float elapsedTime )
{
	Play::ClearDrawingBuffer( Play::cBlack );
	//Play::DrawDebugText( { DISPLAY_WIDTH / 2, DISPLAY_HEIGHT / 2 }, "(._.)" );
	UpdateCoin();
	Play::PresentDrawingBuffer();
	return Play::KeyDown( VK_ESCAPE );
}

// Gets called once when the player quits the game 
int MainGameExit( void )
{
	Play::DestroyManager();
	return PLAY_OK;
}

void UpdateCoin() {
	GameObject& coin = Play::GetGameObjectByType(TYPE_COIN);
	Play::DrawObject(coin);
	if (Play::KeyDown(VK_UP)) {
		coin.velocity += {0, -1};
	}
	if (Play::KeyDown(VK_DOWN)) {
		coin.velocity += {0, 1};
	}
	if (Play::KeyDown(VK_LEFT)) {
		coin.velocity += {}
	}
	if (Play::KeyDown(VK_RIGHT)) {

	}
}
