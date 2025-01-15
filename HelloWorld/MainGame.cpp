//REMAINING TASKS
//fix behind digging
//fix turning up and left
//add score
//add rock
//add enemy player interactions
//add player attacks
//IF TIME
//add ghosting
//add more levels



#define PLAY_IMPLEMENTATION
#define PLAY_USING_GAMEOBJECT_MANAGER
#include "Play.h"
#include <windows.h>
#include <iostream>
#include <fstream>
#include <cmath>

void LogMessage(const char* message) {
	OutputDebugStringA(message);
	OutputDebugStringA("\n");
}

int DISPLAY_WIDTH = 256;
int DISPLAY_HEIGHT = 224;
int DISPLAY_SCALE = 3;

struct GameState {
	float timer = 0;
	int spriteId = 0;
	bool updateTimer = false;
	int pos[2] = { 5, 5 };
	bool moving = false;
	int moveDir = 1; //0 = n, 1 = e, 2 = s, 3 = w
	bool frameState = false;
	int massCentre[2] = { 0, 0 };
	bool digging = true;
	std::string sprite = "taizoWalk_8";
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
int score = 0;
int highScore = 10000;
int roundNo = 1;
float timer = 0;

RECT gameWindow = { 8, 32, 199, 223 };

enum goType {
	TYPE_NOONE = -1,
	TYPE_PLAYER,
	TYPE_DIRT,
	TYPE_SCORE,
	TYPE_ROCK,
	TYPE_POOKA,
	TYPE_FYGAR
};

enum levelDataType {
	pooka,
	fygar,
	rock,
	hole
};

class Dirt {
public:
	Dirt() {
		layer = 'A';
		state = 0;
		goId = 0;
	}
	Dirt(char _layer, int _state, int _goId, std::vector<int> _pos) {
		layer = _layer;
		state = _state;
		goId = _goId;
		pos = _pos;
	}
	int GetState() {
		return state;
	}
	int GetID() {
		return goId;
	}
	int GetSide(int dir) {
		return sides[dir];
	}
	std::vector<int> GetPos() {
		return pos;
	}
	void UpdateState() {
		state = 8 * sides[0] + 4 * sides[1] + 2 * sides[2] + sides[3];
	}
	void SetSides(int axis, bool pos) {
		if (pos) { //axis = 0 > 1, axis = 1 > 2
			sides[axis + 1] = 1;
			//LogMessage(("| Moving along axis " + std::to_string(axis) + " towards pos, set side " + std::to_string(axis + 1) + " to 1.").c_str());
		}
		else { //axis = 0 > 3, axis = 1 > 0
			sides[((axis + 1) % 2) * 3] = 1;
			//LogMessage(("| Moving along axis " + std::to_string(axis) + " towards neg, set side " + std::to_string(axis * 3) + " to 1.").c_str());
		}

		UpdateState();
	}
	void SetSides(int val) {
		if (val >= 8) {
			sides[0] = 1;
			val -= 8;
		}
		if (val >= 4) {
			sides[1] = 1;
			val -= 4;
		}
		if (val >= 2) {
			sides[2] = 1;
			val -= 2;
		}
		if (val >= 1) {
			sides[3] = 1;
		}
		UpdateState();
	}
private:
	char layer;
	int state;
	int goId;
	int sides[4] = { 0, 0, 0, 0 };
	std::vector<int> pos = { 0, 0 };
};

class Enemy {
public:
	Enemy(int _id, int _type) {
		id = _id;
		type = _type;
	}
	void SetTargetPos(int _posX, int _posY) {
		targetPos = { _posX, _posY };
	}
	void SetVelocity(int moveDir) {
		velocity[0] = (moveDir == 3) ? -1 : (moveDir == 1) ? 1 : 0;
		velocity[1] = (moveDir == 0) ? -1 : (moveDir == 2) ? 1 : 0;
	}
	void SetVelocity(int _velX, int _velY) {
		velocity[0] = _velX;
		velocity[1] = _velY;
	}
	void SetAxis(int _axis) {
		axis = _axis;
	}
	void SetFacing(int _facing) {
		facing = _facing;
	}
	int GetID() {
		return id;
	}
	int GetType() {
		return type;
	}
	std::vector<int> GetTargetPos() {
		return targetPos;
	}
	int GetVelocity(int num) {
		return velocity[num];
	}
	int GetAxis() {
		return axis;
	}
	bool GetFrameState() {
		return frameState;
	}
	int GetFacing() {
		return facing;
	}
	void UpdateFrameState() {
		frameState = ((int)(timer * 3) % 2 == 1);
	}
private:
	int id;
	int type; //4 = pooka, 5 = fygar
	std::vector<int> targetPos = { 0, 0 };
	int velocity[2] = { 0, 0 };
	int axis = 0;
	bool frameState = false;
	int facing = 1;
};

std::vector<std::vector<Dirt>> dirtGrid(12, std::vector<Dirt>(12));
std::vector<int> rocks;
std::vector<Enemy> enemies;


//current taizo movement
void DirtCollision(Point2D oldPos) {
	int oldCoords[2] = { (oldPos.x - 8) / 16, (oldPos.y - 32) / 16 };

	//LogMessage(("Moving from (" + std::to_string(oldCoords[0]) + ", " + std::to_string(oldCoords[1]) + ") to (" + std::to_string(taizo_GameState.pos[0]) + ", " + std::to_string(taizo_GameState.pos[1]) + ")").c_str());

	int axis = (oldCoords[0] == taizo_GameState.pos[0]) ? 1 : 0;
	//LogMessage(("axis = (" + std::to_string(oldCoords[0]) + " == " + std::to_string(taizo_GameState.pos[0]) + ") : " + std::to_string(axis)).c_str());

	bool pos = (oldCoords[axis] < taizo_GameState.pos[axis]);

	int rockCollisionNum = 0;
	for (int i : rocks) rockCollisionNum += (Play::IsColliding(Play::GetGameObjectByType(TYPE_PLAYER), Play::GetGameObject(i))) ? 1 : 0;

	if (rockCollisionNum == 0) {
		dirtGrid[oldCoords[1]][oldCoords[0]].SetSides(axis, pos);

		dirtGrid[taizo_GameState.pos[1]][taizo_GameState.pos[0]].SetSides(axis, !pos);
	}
}

void MoveTo(Point2D destination) {
	GameObject& taizo = Play::GetGameObjectByType(TYPE_PLAYER);;
	Point2D dist = destination - taizo.pos;
	taizo.pos.x += (dist.x > 0) ? 0.5 : (dist.x < 0) ? -0.5 : 0;
	taizo.pos.y += (dist.y > 0) ? 0.5 : (dist.y < 0) ? -0.5 : 0;

	taizo_GameState.moving = (taizo.pos != destination);
}

void UpdateTaizo() {
	GameObject& taizo = Play::GetGameObjectByType(TYPE_PLAYER);

	int walkState1 = -1;
	int walkState2 = -1;

	Point2D oldPos = taizo.pos;
	if (!taizo_GameState.moving) {
		taizo_GameState.moving = true; //enable for gridlock
		switch (input.priorityKey) {
			case 'W':
				walkState1 = Play::GetSpriteId("taizoWalkUpA");
				walkState2 = Play::GetSpriteId("taizoWalkUpB");
				//taizo.velocity = { 0, -1 };
				taizo_GameState.pos[1] -= 1;
				break;
			case 'A':
				walkState1 = Play::GetSpriteId("taizoWalkLeftA");
				walkState2 = Play::GetSpriteId("taizoWalkLeftB");
				//taizo.velocity = { -1, 0 };
				taizo_GameState.pos[0] -= 1;
				break;
			case 'S':
				walkState1 = Play::GetSpriteId("taizoWalkDownA");
				walkState2 = Play::GetSpriteId("taizoWalkDownB");
				//taizo.velocity = { 0, 1 };
				taizo_GameState.pos[1] += 1;
				break;
			case 'D':
				walkState1 = Play::GetSpriteId("taizoWalkRightA");
				walkState2 = Play::GetSpriteId("taizoWalkRightB");
				//taizo.velocity = { 1, 0 };
				taizo_GameState.pos[0] += 1;
				break;
			default:
				taizo_GameState.moving = false;
				break;
		}
		if (taizo_GameState.moving && taizo_GameState.pos[0] > -1 && taizo_GameState.pos[0] < 12 && taizo_GameState.pos[1] > -1 && taizo_GameState.pos[1] < 12) {
			MoveTo(Point2D(taizo_GameState.pos[0] * 16 + 8, taizo_GameState.pos[1] * 16 + 32)); //enable for gridlock
			DirtCollision(oldPos);
		}
	}
	
	MoveTo(Point2D(taizo_GameState.pos[0] * 16 + 8, taizo_GameState.pos[1] * 16 + 32)); //enable for gridlock
	
	//checks if any other movement key has been input
	if (walkState1 != -1 && walkState1 != NULL) taizo.spriteId = ((int)(taizo_GameState.timer * 100) % 2 == 1) ? walkState1 : walkState2;

	//allows timer to update if movement was made
	taizo_GameState.updateTimer = (walkState1 != -1);

	Play::UpdateGameObject(taizo);
	//taizo.pos = (taizo.pos.x > 184 || taizo.pos.x < 8 || taizo.pos.y > 208 || taizo.pos.y < 32) ? oldPos : taizo.pos; //this is wrong? i dont think it is anymore but maybe
	
	int rockCollisionNum = 0;
	for (int i : rocks) {
		rockCollisionNum += (Play::IsColliding(taizo, Play::GetGameObject(i)));
	}

	if (taizo.pos.x > 184 || taizo.pos.x < 8 || taizo.pos.y > 208 || taizo.pos.y < 32 || rockCollisionNum > 0) {
		taizo.pos = oldPos;
		taizo_GameState.pos[1] = (oldPos.y - 32) / 16;
		taizo_GameState.pos[0] = (oldPos.x - 8) / 16;
		taizo_GameState.moving = false;
	}

	//if (taizo.pos != oldPos) DirtCollision(oldPos);
	taizo_GameState.pos[0] += (taizo_GameState.pos[0] > 11) ? -1 : (taizo_GameState.pos[0] < 0) ? 1 : 0;
	taizo_GameState.pos[1] += (taizo_GameState.pos[1] > 11) ? -1 : (taizo_GameState.pos[1] < 0) ? 1 : 0;
	taizo.velocity = { 0, 0 };
	Play::DrawObject(taizo);
}



static void TaizoSprite() {
	taizo_GameState.sprite = (!taizo_GameState.digging) ? "taizoWalk_8" : "taizoDig_8";
}

void DirtCollisionRework(Dirt& dirt, int oldPos[2]) {
	GameObject& taizo = Play::GetGameObjectByType(TYPE_PLAYER);

	//
	taizo_GameState.digging = (dirt.GetSide((taizo_GameState.moveDir + 2) % 4) == 0) ? true : false;
	//(("Focus dirt (" + std::to_string(dirt.GetPos()[0]) + ", " + std::to_string(dirt.GetPos()[1]) + ")").c_str());
	//LogMessage(("dirt.GetSide(" + std::to_string(taizo_GameState.moveDir) + " + 2 % 4) = " + std::to_string(dirt.GetSide((taizo_GameState.moveDir + 2) % 4))).c_str());
	//LogMessage(std::to_string((taizo_GameState.moveDir + 2) % 4).c_str());
	//
	
	int nextPos[2] = { oldPos[0], oldPos[1] };
	if (taizo_GameState.moveDir % 2 == 0) nextPos[0] -= (taizo_GameState.moveDir == 0) ? -1 : 1;
	else nextPos[1] -= (taizo_GameState.moveDir == 3) ? -1 : 1;

	nextPos[0] += (nextPos[0] > 11) ? -1 : (nextPos[0] < 0) ? 1 : 0;
	nextPos[1] += (nextPos[1] > 11) ? -1 : (nextPos[1] < 0) ? 1 : 0;

	int dirtPos[2] = { dirt.GetPos()[0], dirt.GetPos()[1] };

	int sideVal =
		(taizo_GameState.moveDir == 0) ? 0b1000 :
		(taizo_GameState.moveDir == 1) ? 0b0100 :
		(taizo_GameState.moveDir == 2) ? 0b0010 :
		0b0001;

	if (nextPos[0] == dirtPos[0] && nextPos[1] == dirtPos[1] && !taizo_GameState.digging) {
		dirtGrid[dirtPos[0]][dirtPos[1]].SetSides(sideVal);
	}

	if (taizo_GameState.moveDir % 2 == 0) nextPos[0] += (taizo_GameState.moveDir == 0) ? -1 : 1;
	else nextPos[1] += (taizo_GameState.moveDir == 3) ? -1 : 1;

	sideVal =
		(taizo_GameState.moveDir == 0) ? 0b0010 :
		(taizo_GameState.moveDir == 1) ? 0b0001 :
		(taizo_GameState.moveDir == 2) ? 0b1000 :
		0b0100;

	if (nextPos[0] == dirtPos[0] && nextPos[1] == dirtPos[1] && taizo_GameState.digging) {
		dirtGrid[dirtPos[0]][dirtPos[1]].SetSides(sideVal);
	}
}

void OnTaizoMove(int oldPos[2]) {
	GameObject& taizo = Play::GetGameObjectByType(TYPE_PLAYER);

	taizo_GameState.digging = false;
	for (std::vector<Dirt> i : dirtGrid) {
		for (Dirt j : i) {
			if (Play::IsColliding(taizo, Play::GetGameObject(j.GetID())) && !taizo_GameState.digging) {
				DirtCollisionRework(j, oldPos);
			}
		}
	}
}

void UpdateTaizoRework() {
	GameObject& taizo = Play::GetGameObjectByType(TYPE_PLAYER);
	int oldMoveDir = taizo_GameState.moveDir; 
	int oldCoords[2] = {taizo_GameState.pos[0], taizo_GameState.pos[1]};
	Point2D oldPos = taizo.pos;
	
	taizo_GameState.moving = true;

	
	switch (input.priorityKey) {
		case 'W':
			taizo_GameState.moveDir = 0;
			taizo.velocity = { 0, -0.75f };
			if (oldMoveDir % 2 == 1) {
				taizo.pos.x = ((int)(taizo.pos.x + taizo_GameState.massCentre[1] - 8) / 16) * 16 + 8;
			}
			break;
		case 'A':
			taizo_GameState.moveDir = 3;
			taizo.velocity = { -0.75f, 0 };
			if (oldMoveDir % 2 == 0) {
				taizo.pos.y = ((int)(taizo.pos.y + taizo_GameState.massCentre[0] - 32) / 16) * 16 + 32;
			}
			break;
		case 'S':
			taizo_GameState.moveDir = 2;
			taizo.velocity = { 0, 0.75f };
			if (oldMoveDir % 2 == 1) {
				taizo.pos.x = ((int)(taizo.pos.x + taizo_GameState.massCentre[1] - 8) / 16) * 16 + 8;
			}
			break;
		case 'D':
			taizo_GameState.moveDir = 1;
			taizo.velocity = { 0.75f, 0 };
			if (oldMoveDir % 2 == 0) {
				taizo.pos.y = ((int)(taizo.pos.y + taizo_GameState.massCentre[0] - 32) / 16) * 16 + 32;
			}
			break;
		default:
			taizo_GameState.moving = false;
	}
	
	//animation
	if (taizo_GameState.moving) {
		taizo.frame = taizo_GameState.moveDir * 2 + taizo_GameState.frameState;

		taizo_GameState.massCentre[0] =
			(taizo.frame == 0) ? 8 :
			(taizo.frame == 1) ? 9 :
			(taizo.frame == 2) ? 9 :
			(taizo.frame == 3) ? 9 :
			(taizo.frame == 4) ? 7 :
			(taizo.frame == 5) ? 6 :
			(taizo.frame == 6) ? 9 : 
			9;

		taizo_GameState.massCentre[1] =
			(taizo.frame == 0) ? 9 :
			(taizo.frame == 1) ? 9 :
			(taizo.frame == 2) ? 7 :
			(taizo.frame == 3) ? 6 :
			(taizo.frame == 4) ? 9 :
			(taizo.frame == 5) ? 9 :
			(taizo.frame == 6) ? 8 : 
			9;
	}

	taizo_GameState.updateTimer = taizo_GameState.moving;

	taizo_GameState.frameState = ((int)(taizo_GameState.timer * 100) % 2 == 1);
	
	Play::UpdateGameObject(taizo);
	taizo.velocity = { 0, 0 };

	//
	int rockCollisionNum = 0;
	for (int i : rocks) {
		rockCollisionNum += (Play::IsColliding(taizo, Play::GetGameObject(i)));
	}

	if (taizo.pos.x > 184 || taizo.pos.x < 8 || taizo.pos.y > 208 || taizo.pos.y < 32 || rockCollisionNum > 0) {
		taizo.pos = oldPos;
		taizo_GameState.pos[1] = (oldPos.y - 32) / 16;
		taizo_GameState.pos[0] = (oldPos.x - 8) / 16;
		taizo_GameState.moving = false;
	}
	//

	OnTaizoMove(oldCoords);

	taizo_GameState.pos[0] = (int)((taizo.pos.y + taizo_GameState.massCentre[0] - 32) / 16);
	taizo_GameState.pos[1] = (int)((taizo.pos.x + taizo_GameState.massCentre[1] - 8) / 16);

	//LogMessage(("pos = [" + std::to_string(taizo_GameState.pos[0]) + "][" + std::to_string(taizo_GameState.pos[1]) + "]").c_str());

	//DEBUG CONTROLS
	if (Play::KeyPressed('I')) {
		//move up one unit
		taizo.pos.x = (taizo_GameState.pos[1]) * 16 + 8;
		taizo.pos.y = (taizo_GameState.pos[0] - 1) * 16 + 32;
	}
	if (Play::KeyPressed('J')) {
		//move left one unit
		taizo.pos.x = (taizo_GameState.pos[1] - 1) * 16 + 8;
		taizo.pos.y = (taizo_GameState.pos[0]) * 16 + 32;
	}
	if (Play::KeyPressed('K')) {
		//move down one unit
		taizo.pos.x = (taizo_GameState.pos[1]) * 16 + 8;
		taizo.pos.y = (taizo_GameState.pos[0] + 1) * 16 + 32;
	}
	if (Play::KeyPressed('L')) {
		//move right one unit
		taizo.pos.x = (taizo_GameState.pos[1] + 1) * 16 + 8;
		taizo.pos.y = (taizo_GameState.pos[0]) * 16 + 32;
	}
	if (Play::KeyPressed('M')) {
		//recenter
		taizo.pos.x = (taizo_GameState.pos[1]) * 16 + 8;
		taizo.pos.y = (taizo_GameState.pos[0]) * 16 + 32;
	}

	TaizoSprite();
	taizo.spriteId = Play::GetSpriteId(taizo_GameState.sprite.c_str());
	Play::DrawObject(taizo);
}






//LEVEL START FUNCTIONS
//these functions run once at the beginning of each level

static void SetupGrid() {
	//Destroy all existing dirt GameObjects
	if (Play::GetGameObjectByType(TYPE_DIRT).type != -1) {
		for (int i : Play::CollectGameObjectIDsByType(TYPE_DIRT)) {
			Play::DestroyGameObject(i);
		}
	}

	//Fill a 12x12 grid with dirt objects
	for (int i = 0; i < 12; i++) {
		for (int j = 0; j < 12; j++) {
			if (i < 3) dirtGrid[i][j] = Dirt('A', 0, Play::CreateGameObject(TYPE_DIRT, { 16 * j + 8, 16 * i + 32 }, 8, "dirtA"), { i, j });
			else if (i < 6) dirtGrid[i][j] = Dirt('B', 0, Play::CreateGameObject(TYPE_DIRT, { 16 * j + 8, 16 * i + 32 }, 8, "dirtB"), { i, j });
			else if (i < 9) dirtGrid[i][j] = Dirt('C', 0, Play::CreateGameObject(TYPE_DIRT, { 16 * j + 8, 16 * i + 32 }, 8, "dirtC"), { i, j });
			else dirtGrid[i][j] = Dirt('D', 0, Play::CreateGameObject(TYPE_DIRT, { 16 * j + 8, 16 * i + 32 }, 8, "dirtD"), { i, j });
		}
	}
}

static void SpawnEnemy(levelDataType dataType, int y, int x) {
	//LogMessage(("Spawned " + std::to_string(dataType) +" at position (" + std::to_string(y) + ", " + std::to_string(x) + ")").c_str());
	int type = (dataType == pooka) ? TYPE_POOKA : TYPE_FYGAR;
	std::string sprite = (dataType == pooka) ? "pooka_8" : "fygar_14";
	enemies.push_back(Enemy(Play::CreateGameObject(type, { x * 16 + 8, y * 16 + 32 }, 8, sprite.c_str()), type));
	//EnemyPathfind(enemies.size() - 1);
}

static void SpawnRock(int y, int x) {
	rocks.push_back(Play::CreateGameObject(TYPE_ROCK, { x * 16 + 8, y * 16 + 32 }, 8, "rock_4"));
}

static int ReadData(levelDataType dataType, std::string levelData, int pointer) {
	int count = levelData[pointer] * 16;
	count -= (count > 912) ? 880 : 768;
	pointer++;
	count += (levelData[pointer] > 57) ? levelData[pointer] - 55 : levelData[pointer] - 48;

	//LogMessage(("count = " + std::to_string(count)).c_str());

	pointer += 2;

	for (int i = 0; i < count; i++) {
		//LogMessage(("Pointer = " + std::to_string(pointer)).c_str());

		int y = levelData[pointer];
		int x = levelData[pointer + 1];
		y -= (y > 57) ? 55 : 48;
		x -= (x > 57) ? 55 : 48;

		switch (dataType) {
			case pooka:
			case fygar:
				SpawnEnemy(dataType, y, x);
				break;
			case rock:
				SpawnRock(y, x);
				break;
			case hole:
				int state = levelData[pointer + 2];
				state -= (state > 57) ? 55 : 48;
				dirtGrid[y][x].SetSides(state);
				pointer++;
		}
		pointer += 3;
	}

	return pointer;
}

static void LevelSetup() {
	//1. open levelData
	std::ifstream levelDataF("dd_levelData.txt");
	std::string levelData;
	for (int i = 0; i <= roundNo; i++) {
		std::getline(levelDataF, levelData);
	}
	int pointer = 0;

	//LogMessage(("levelData > " + levelData).c_str());

	//2. setup/reset grid
	SetupGrid();

	//3. create pookas, fygars, rocks and holes
	levelDataType ldArr[4] = { pooka, fygar, rock, hole };
	for (levelDataType i : ldArr) {
		pointer = ReadData(i, levelData, pointer);
	}

	//4. create taizo
	if (Play::GetGameObjectByType(TYPE_PLAYER).type != -1) {
		Play::DestroyGameObjectsByType(TYPE_PLAYER);
	}
	int taizoId = Play::CreateGameObject(TYPE_PLAYER, { 88, 112 }, 8, "taizoWalk_8");
	Play::GetGameObject(taizoId).frame = 2;
	taizo_GameState.pos[0] = 5;
	taizo_GameState.pos[1] = 5;
}



//GENERAL UPDATE FUNCTIONS
//these functions run every frame to handle game mechanics

static void GetInputs() {
	input.w = Play::KeyDown('W');
	input.a = Play::KeyDown('A');
	input.s = Play::KeyDown('S');
	input.d = Play::KeyDown('D');

	//in case multiple keys are down, the priority key will be read as the only key down
	input.priorityKey = (input.w) ? 'W' : (input.s) ? 'S' : (input.d) ? 'D' : (input.a) ? 'A' : 0;
}

static void EnemyPathfind(int enemyID) {
	Enemy& enemy = enemies[enemyID];
	int goID = enemy.GetID();

	//Find all dirt objects colliding with enemy
	std::vector<int> collidedDirt = { };

	for (int i = 0; i < 12; i++) {
		for (int j = 0; j < 12; j++) {
			if (Play::IsColliding(Play::GetGameObject(goID), Play::GetGameObject(dirtGrid[j][i].GetID()))) {
				collidedDirt.push_back(dirtGrid[j][i].GetID());
			}
		}
	}

	//For each dirt object colliding with enemy, check state
	std::vector<int> cdStates = { };

	for (int i : collidedDirt) {
		int y = (Play::GetGameObject(i).pos.y - 32) / 16;
		int x = (Play::GetGameObject(i).pos.x - 8) / 16;

		cdStates.push_back(dirtGrid[y][x].GetState());
	}

	//Check which directions enemy can move in
	int moveDirections = 0b0000;

	for (int i : cdStates) {
		for (int j = 0; j < 4; j++) {
			if ((i >> j) % 2 == 1 && (moveDirections >> j) % 2 == 0) {
				moveDirections += pow(2, j);
			}
		}
	}

	//Pick a random direction from moveDirections
	int moveCount = 0;
	for (int i = 0; i < 4; i++) {
		moveCount += ((moveDirections >> i) % 2);
	}

	if (moveCount == 0) return;

	int rng = Play::RandomRoll(moveCount);
	int moveDir = 0;
	int it = 0;
	for (int i = 0; i < 4; i++) {
		it += ((moveDirections >> i) % 2);
		if (rng == it) {
			moveDir = 3 - i;
			break;
		}
	}

	//Movement direction has been picked, square root of which is stored in moveDir
	//Find furthest point in direction selected
	int targetPosX = 0;
	int targetPosY = 0;

	for (int i : collidedDirt) {
		int y = (Play::GetGameObject(i).pos.y - 32) / 16;
		int x = (Play::GetGameObject(i).pos.x - 8) / 16;
		targetPosX = (Play::GetGameObject(i).pos.x - 8) / 16;
		targetPosY = (Play::GetGameObject(i).pos.y - 32) / 16;
	}

	bool targetFound = false;
	do {
		//Move target coords in move direction
		switch (moveDir) {
		case 0: // up
			targetPosY -= 1;
			break;
		case 1: // right
			targetPosX += 1;
			break;
		case 2: // down
			targetPosY += 1;
			break;
		case 3: // left
			targetPosX -= 1;
			break;
		}

		//Check if target is reached
		targetFound = (dirtGrid[targetPosY][targetPosX].GetSide(moveDir) == 0);
	} while (!targetFound);

	enemy.SetTargetPos(targetPosX * 16 + 8, targetPosY * 16 + 32);
	enemy.SetVelocity(moveDir);
	enemy.SetAxis((moveDir + 1) % 2);
}

static void EnemyAI(int enemyID) {
	Enemy& enemy = enemies[enemyID];
	GameObject& goEnemy = Play::GetGameObject(enemy.GetID());

	enemy.UpdateFrameState();

	if (enemy.GetVelocity(0) == 0 && enemy.GetVelocity(1) == 0) EnemyPathfind(enemyID);

	goEnemy.velocity = { enemy.GetVelocity(0) * 0.75f, enemy.GetVelocity(1) * 0.75f };

	if (enemy.GetVelocity(0) != 0) {
		int facing = (enemy.GetVelocity(0) == -1) ? 3 : 1;
		enemy.SetFacing(facing);
	}

	int faceMod = (enemy.GetType() == TYPE_POOKA) ? 3 : 6;
	goEnemy.frame = (((enemy.GetFacing() % 3) + 1) % 2) * faceMod + enemy.GetFrameState();

	Play::UpdateGameObject(goEnemy);
	goEnemy.velocity = { 0, 0 };

	//check if enemy has moved past target
	int pos[2] = {goEnemy.pos.x, goEnemy.pos.y};
	int axis = enemy.GetAxis();

	if ((enemy.GetTargetPos()[axis] - pos[axis]) * enemy.GetVelocity(axis) <= 0) {
		EnemyPathfind(enemyID);
	}
}

static void UpdateEnemies() {
	for (int i = 0; i < enemies.size(); i++) {
		EnemyAI(i);
	}
}



//DRAWING FUNCTIONS
//these functions run every frame to display sprites/objects

static void DrawGrid() {
	for (int i = 0; i < 12; i++) {
		for (int j = 0; j < 12; j++) {
			Play::DrawObject(Play::GetGameObject(dirtGrid[j][i].GetID()));
			Play::DrawSprite("dirtOverlay_16", Play::GetGameObject(dirtGrid[j][i].GetID()).pos, dirtGrid[j][i].GetState());
		}
	}
}

static void DrawRocks() {
	for (int i : rocks) {
		Play::DrawObject(Play::GetGameObject(i));
	}
}

static void DrawEnemies() {
	for (Enemy i : enemies) {
		Play::DrawObject(Play::GetGameObject(i.GetID()));
	}
}

static void DrawFlowers() {
	for (int i = 0; i < roundNo / 10; i++) {
		if (i > 11) break;
		int frameNo = ((roundNo / 10) % 2) + 1;
		if (i % 2 == 1) frameNo = (frameNo == 1) ? 2 : 1;
		Play::DrawSprite("ddFlower_3", { 184 - 16 * i, 9 }, frameNo);
	}
	for (int i = 0; i < roundNo % 10; i++) {
		if (i + roundNo / 10 > 11) break;
		Play::DrawSprite("ddFlower_3", { 184 - 16 * (i + roundNo / 10), 9 }, 0);
	}
}

static int ReadLetter(char ch) {
	//Utility function used by DrawWord() to convert char into sprite frame number
	switch (ch) {
		case '0':
			return 0;
		case '1':
			return 1;
		case '2':
			return 2;
		case '3':
			return 3;
		case '4':
			return 4;
		case '5':
			return 5;
		case '6':
			return 6;
		case '7':
			return 7;
		case '8':
			return 8;
		case '9':
			return 9;
		case 'a':
			return 10;
		case 'b':
			return 11;
		case 'c':
			return 12;
		case 'd':
			return 13;
		case 'e':
			return 14;
		case 'f':
			return 15;
		case 'g':
			return 16;
		case 'h':
			return 17;
		case 'i':
			return 18;
		case 'j':
			return 19;
		case 'k':
			return 20;
		case 'l':
			return 21;
		case 'm':
			return 22;
		case 'n':
			return 23;
		case 'o':
			return 24;
		case 'p':
			return 25;
		case 'q':
			return 26;
		case 'r':
			return 27;
		case 's':
			return 28;
		case 't':
			return 29;
		case 'u':
			return 30;
		case 'v':
			return 31;
		case 'w':
			return 32;
		case 'x':
			return 33;
		case 'y':
			return 34;
		case 'z':
			return 35;
		case '!':
			return 36;
		case '.':
			return 37;
		case '\'':
			return 38;
		case '©':
			return 39;
		default:
			return 0;
	}
}

static void DrawWord(std::string str, std::string sprite, int xPos, int yPos) {
	//Utility function used by DrawUI() to convert strings into letter sprites
	std::reverse(str.begin(), str.end());
	for (int i = 0; i < str.length(); i++) {
		int frameNo = ReadLetter(str[i]);
		Play::DrawSprite(sprite.c_str(), { xPos - 8 * i, yPos }, frameNo);
	}
}

static void DrawUI() {
	//HI-
	DrawWord("hi", "ddTextRed_40", 208, 16);
	Play::DrawLine({ 218, 19 }, { 222, 19 }, Play::cRed);

	//SCORE
	DrawWord("score", "ddTextRed_40", 240, 24);

	//high score number
	DrawWord(std::to_string(highScore), "ddTextWhite_40", 240, 32);

	//1UP
	DrawWord("1up", "ddTextRed_40", 216, 56);

	//player one score number
	DrawWord(std::to_string(score), "ddTextWhite_40", 240, 64);

	//ROUND
	DrawWord("round", "ddTextWhite_40", 232, 200);

	//round number
	DrawWord(std::to_string(roundNo), "ddTextWhite_40", 240, 208);
}

static void DrawBorders() {
	//ALL FOR DEBUGGING, REMOVE IN FINAL PRODUCT

	bool outerRim = false;
	if (outerRim) {
		Play::DrawLine({ (int)gameWindow.left, (int)gameWindow.top }, { (int)gameWindow.left, (int)gameWindow.bottom }, Play::cRed);
		Play::DrawLine({ (int)gameWindow.left, (int)gameWindow.bottom }, { (int)gameWindow.right, (int)gameWindow.bottom }, Play::cRed);
		Play::DrawLine({ (int)gameWindow.right, (int)gameWindow.bottom }, { (int)gameWindow.right, (int)gameWindow.top }, Play::cRed);
		Play::DrawLine({ (int)gameWindow.right, (int)gameWindow.top }, { (int)gameWindow.left, (int)gameWindow.top }, Play::cRed);
	}

	bool gridLines = true;
	if (gridLines) {
		for (int i = 0; i < 12; i++) {
			Play::DrawLine({ 16 * i + 8, (int)gameWindow.top }, { 16 * i + 8, (int)gameWindow.bottom }, Play::cOrange);
			Play::DrawLine({ (int)gameWindow.left, 16 * i + 32 }, { (int)gameWindow.right, 16 * i + 32 }, Play::cOrange);
		}
	}
}

static void DrawEverything() {
	Play::ClearDrawingBuffer(Play::cBlack);
	//DRAW ORDER
	//dirt and overlay
	DrawGrid();

	//rocks
	DrawRocks();

	//enemies
	DrawEnemies();

	//taizo
	UpdateTaizoRework(); //replace with drawing function later

	//flowers
	DrawFlowers();

	//ui
	DrawUI();

	//debug borders
	//DrawBorders();

	//Play::DrawLine({ 0, 0 }, Play::GetGameObjectByType(TYPE_PLAYER).pos + Point2D(taizo_GameState.massCentre[1], taizo_GameState.massCentre[0]), Play::cMagenta);

	Play::PresentDrawingBuffer();
}





// The entry point for a PlayBuffer program
void MainGameEntry(PLAY_IGNORE_COMMAND_LINE) {
	Play::CreateManager(DISPLAY_WIDTH, DISPLAY_HEIGHT, DISPLAY_SCALE);
	
	LevelSetup();
}

// Called by PlayBuffer every frame (60 times a second!)
bool MainGameUpdate(float elapsedTime) {
	if (taizo_GameState.updateTimer) taizo_GameState.timer += elapsedTime;
	timer += elapsedTime;
	highScore = (score > highScore) ? score : highScore;
	GetInputs();
	UpdateEnemies();
	DrawEverything();
	roundNo += (Play::KeyPressed(VK_SPACE)) ? 1 : 0;
	return Play::KeyDown(VK_ESCAPE);
}

// Gets called once when the player quits the game 
int MainGameExit(void) {
	Play::DestroyManager();
	return PLAY_OK;
}

