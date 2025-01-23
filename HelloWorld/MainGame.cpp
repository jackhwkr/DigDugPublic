//REMAINING TASKS
//ADD DEATH SCREEN/END SCREEN SUPER DUPER IMPORTANT DONT FORGET
//sound holy moly how did i forget about sound
//improve enemy movement if time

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
	bool alive = true;
	bool canHose = true;
	bool attacking = false;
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

float oldTimer = 0;
float deltaTime = 0;

bool deathAnim = false;
int lives = 3;
bool deathCD = false;
int scene = 2; //0
int hoseState = 0;
float hoseTimer = 0;
bool freezeGame = false;

RECT gameWindow = { 8, 32, 199, 223 };

enum goType {
	TYPE_NOONE = -1,
	TYPE_PLAYER,
	TYPE_DIRT,
	TYPE_SCORE,
	TYPE_ROCK,
	TYPE_POOKA,
	TYPE_FYGAR,
	TYPE_HOSE,
	TYPE_DEBUG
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
		bool initEmpty = (state == 0);
		state = 8 * sides[0] + 4 * sides[1] + 2 * sides[2] + sides[3];
		if (initEmpty && state != 0) score += 10;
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
	void SetStunned(bool _stunned) {
		stunned = _stunned;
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
	bool GetStunned() {
		return stunned;
	}
	bool GetAlive() {
		return alive;
	}
	int GetInflationProgress() {
		return inflationProgress;
	}
	void UpdateFrameState() {
		frameState = ((int)(timer * 3) % 2 == 1);
	}
	void Die() {
		Play::GetGameObject(id).pos = { -100, -100 };
		alive = false;
		score += (type - 3) * 500;
	}
	void UpdateStunTimer() {
		//stunTimer += (stunTimer >= 3) ? timer - oldTimer : stunTimer;
		stunTimer += (stunTimer < 4) ? deltaTime : 0;
		LogMessage(("stunTimer increased to " + std::to_string(stunTimer)).c_str());
		LogMessage(("stunTimer shouldve increased by " + std::to_string(deltaTime)).c_str());
		//stunTimer = (!stunned) ? 0 : stunTimer; //I DONT KNOW???
		inflationProgress = (stunTimer < 4) ? int(stunTimer) : inflationProgress;
		if (stunTimer >= 4) Die();
	}

	float GetStunTimer() {
		return stunTimer;
	}
	void StunTimeout() {
		stunTimer = (stunTimer > deltaTime) ? stunTimer - deltaTime : 0;
		inflationProgress = (stunTimer < 4) ? int(stunTimer) : inflationProgress;
	}
private:
	int id;
	int type; //4 = pooka, 5 = fygar
	std::vector<int> targetPos = { 0, 0 };
	int velocity[2] = { 0, 0 };
	int axis = 0;
	bool frameState = false;
	int facing = 1;
	bool stunned = false;
	bool alive = true;
	float stunTimer = 0;
	int inflationProgress = 0;
};

std::vector<std::vector<Dirt>> dirtGrid(12, std::vector<Dirt>(12));
std::vector<int> rocks;
std::vector<Enemy> enemies;
std::vector<int> hoseParts;
//std::vector<int> hoseHitbox;
int hoseHitboxId = -1;
std::vector<int> stunnedEnemies;


static void Die() {
	GameObject& taizo = Play::GetGameObjectByType(TYPE_PLAYER);
	taizo_GameState.alive = false;
	timer = 0;
	//Play::SetSprite(taizo, "taizoDie_16", 1);
	//taizo.spriteId = Play::GetSpriteId("taizoDie_16");
	taizo_GameState.sprite = "taizoDie_16";
	//LogMessage("diesprite");
	Play::GetGameObjectByType(TYPE_PLAYER).frame = taizo_GameState.moveDir * 4;
	deathAnim = true;
}

static void Inflation(int enemyPtr) {
	enemies[enemyPtr].UpdateStunTimer();
	LogMessage(std::to_string(enemies[enemyPtr].GetStunTimer()).c_str());
}

//

static int TaizoAttack() {
	for (int i = 0; i < enemies.size(); i++) {
		//VECBOX for (int j : hoseHitbox) {
		//VECBOX 	if (Play::IsColliding(Play::GetGameObject(enemies[i].GetID()), Play::GetGameObject(j))) {
		//VECBOX 		//enemies[i].Die();
		//VECBOX 		Inflation(i);
		//VECBOX 		return i;
		//VECBOX 	}
		//VECBOX }
		if (Play::IsColliding(Play::GetGameObject(enemies[i].GetID()), Play::GetGameObject(hoseHitboxId))) {
			taizo_GameState.attacking = true;
			Inflation(i);
			//LogMessage("Attacking");
			return i;
		}
	}
	taizo_GameState.attacking = false;
	//LogMessage("Not");
	return -1;
}

static void DestroyHose() {
	//taizo_GameState.canHose = false;
	if (Play::GetGameObjectByType(TYPE_HOSE).type != -1) {
		taizo_GameState.canHose = false;
		for (int i : hoseParts) {
			//LogMessage(("Deleting object with ID " + std::to_string(i)).c_str());
			Play::DestroyGameObject(i);
		}
		hoseParts.clear();
	}
}

static void Hose() {
	//Point2D centrePos = (taizo_GameState.)
	Point2D centrePos = { 0, 0 };
	Point2D moveMod = { 0, 0 };
	switch (taizo_GameState.moveDir) {
		case 0:
			centrePos = { 6, 1 };
			moveMod = { 0, -1 };
			break;
		case 1:
			centrePos = { 14, 10 };
			moveMod = { 1, 0 };
			break;
		case 2:
			centrePos = { 6, 14 };
			moveMod = { 0, 1 };
			break;
		case 3:
			centrePos = { 1, 10 };
			moveMod = { -1, 0 };
			break;
	}

	std::vector<Point2D> positions = { Play::GetGameObjectByType(TYPE_PLAYER).pos + centrePos};
	std::string spriteSheets[2] = { "udHose_33", "lrHose_33" };

	/*Point2D moveMod = (taizo_GameState.moveDir == 0) ? Point2D(0, -1) :
		(taizo_GameState.moveDir == 1) ? Point2D(1, 0) :
		(taizo_GameState.moveDir == 2) ? Point2D(0, 1) :
		Point2D(-1, 0);
		*/

	//Point2D taizoPos = Play::GetGameObjectByType(TYPE_PLAYER).pos;
	for (int i = 0; i < 32; i++) {
		positions.push_back(positions[positions.size() - 1] + moveMod);
	}

	//LogMessage(("taizo pos = " + std::to_string(Play::GetGameObjectByType(TYPE_PLAYER).pos.x) + ", " + std::to_string(Play::GetGameObjectByType(TYPE_PLAYER).pos.y)).c_str());
	//LogMessage(("using sprite " + spriteSheets[taizo_GameState.moveDir % 2]).c_str());;

	for (int i = 1; i < 33; i++) {
		int id = Play::CreateGameObject(TYPE_HOSE, positions[i], 4, spriteSheets[taizo_GameState.moveDir % 2].c_str());
		hoseParts.push_back(id);
		//LogMessage(("Created hose in position (" + std::to_string(positions[i].x) + ", " + std::to_string(positions[i].y) + ") with frame " + std::to_string(i)).c_str());
		
	}

	//LogMessage("| hoseParts:");
	for (int i : hoseParts) {
		//LogMessage(("| " + std::to_string(i)).c_str());
		//Play::GetGameObject(i).rotation = 90;
		//Play::UpdateGameObject(Play::GetGameObject(i));
	}

	hoseTimer = 0;
}

static void HoseAnim() { //THIS FUNCTION NEEDS WORK, PIXEL DETECTION IS FAULTY
	if ((int)(hoseTimer * 100) < 66) {
		//VECBOX hoseHitbox.clear();
		hoseHitboxId = -1;
		for (int i = 0; i < (int)(hoseTimer * 100) / 2; i++) {
			//Play::GetGameObject(hoseParts[i]).frame = 32; //BAD!
			Play::GetGameObject(hoseParts[i]).frame = 33 - ((int)(hoseTimer * 100) / 2 - i);
			int val = 33 - ((int)(hoseTimer * 100) / 2 - i);
			//VECBOX if (val == 32) {// >= 30 && val <= 32) {
			//VECBOX 	hoseHitbox.push_back(hoseParts[i]);
			//VECBOX }
			hoseHitboxId = (val == 32) ? hoseParts[i] : hoseHitboxId;
		}
	}

	//Point2D shPos = { Play::GetGameObject(hoseHitboxId).pos.x, Play::GetGameObject(hoseHitboxId).pos.y - 8 };
	Point2D shPos = { Play::GetGameObject(hoseHitboxId).pos.x - 8, Play::GetGameObject(hoseHitboxId).pos.y - 8 };
	int smallHitbox = Play::CreateGameObject(TYPE_DEBUG, shPos , 1, "redPixel");
	int collisionCount = 0;
	for (int i = 0; i < 12; i++) {
		for (int j = 0; j < 12; j++) {
			if (Play::IsColliding(Play::GetGameObject(dirtGrid[i][j].GetID()), Play::GetGameObject(smallHitbox))) {
				collisionCount++;

				//read direction hose is moving
				int stateCheck = 3 - taizo_GameState.moveDir;

				//check dirt state
				if (dirtGrid[i][j].GetState() /* >> stateCheck*/ == 0) {
					//LogMessage(("collided with dirtGrid[" + std::to_string(i) + "][" + std::to_string(j) + "]").c_str());
					//LogMessage(("which has a state of " + std::to_string(dirtGrid[i][j].GetState())).c_str());
					DestroyHose();
					Play::DestroyGameObject(smallHitbox);
					//Play::DestroyGameObjectsByType(TYPE_DEBUG);
					return;
				}
			}
		}
	}

	//if (collisionCount == 0) {
	//	DestroyHose();
	//	return;
	//}
	Play::DestroyGameObject(smallHitbox);
	
	int eState = TaizoAttack();
	if (eState == -1) {
		if ((int)(hoseTimer * 100) >= 66) DestroyHose();
		//LogMessage(std::to_string(hoseParts.size()).c_str());
		return;
	}

	enemies[eState].SetStunned(true);

	//add timeout clause
}



static void TaizoSprite() {
	if (taizo_GameState.alive) {
		taizo_GameState.sprite = (!taizo_GameState.digging) ? "taizoWalk_8" : "taizoDig_8";
	}
}

static Dirt NearestDirt() {
	std::vector<Dirt> collidedDirts;

	for (std::vector<Dirt> i : dirtGrid) {
		for (Dirt j : i) {
			if (Play::IsColliding(Play::GetGameObjectByType(TYPE_PLAYER), Play::GetGameObject(j.GetID()))) {
				collidedDirts.push_back(j);
			}
		}
	}

	if (collidedDirts.size() == 1) return collidedDirts[0];

	std::vector<float> dirtDists;

	for (Dirt i : collidedDirts) {
		Point2D taizoPos = Play::GetGameObjectByType(TYPE_PLAYER).pos;
		Point2D dirtPos = Play::GetGameObject(i.GetID()).pos;
		
		Point2D distVec = taizoPos - dirtPos;
		float displacement = sqrtf(pow(distVec.x, 2) + pow(distVec.y, 2));
		dirtDists.push_back(displacement);
	}

	//find smallest value from distances
	float minDistPtr = 0;
	for (int i = 0; i < dirtDists.size(); i++) {
		minDistPtr = (dirtDists[i] < dirtDists[minDistPtr]) ? i : minDistPtr;
	}

	return collidedDirts[minDistPtr];
}

static void DigCheckv2() {
	std::vector<Dirt> collidedDirts;

	//Find all tiles colliding with taizo and add to collidedDirts vector
  	for (std::vector<Dirt> i : dirtGrid) {
		for (Dirt j : i) {
			if (Play::IsColliding(Play::GetGameObject(j.GetID()), Play::GetGameObjectByType(TYPE_PLAYER))) {
				collidedDirts.push_back(j);
			}
		}
	}

	//End function if taizo is only colliding with one tile ??????????????????
	if (collidedDirts.size() == 1) return;

	//Determine which tile is in front or behind taizo
	int gpPtr = 0;
	switch (taizo_GameState.moveDir) {
		case 0:
			gpPtr = (collidedDirts[1].GetPos()[0] < collidedDirts[0].GetPos()[0]) ? 1 : 0;
			break;
		case 1:
			gpPtr = (collidedDirts[1].GetPos()[1] > collidedDirts[0].GetPos()[1]) ? 1 : 0;
			break;
		case 2:
			gpPtr = (collidedDirts[1].GetPos()[0] > collidedDirts[0].GetPos()[0]) ? 1 : 0;
			break;
		case 3:
			gpPtr = (collidedDirts[1].GetPos()[1] < collidedDirts[0].GetPos()[1]) ? 1 : 0;
			break;
	}

	Dirt faceDirt = collidedDirts[gpPtr];
	Dirt rearDirt = collidedDirts[(gpPtr + 1) % 2];

	//Determine which sides should be affected
	int faceSide = taizo_GameState.moveDir; 
	faceSide += (faceSide % 2 == 0) ? 1 : -1;
	//faceSide = pow(2, faceSide);

	int rearSide = (3 - taizo_GameState.moveDir);
	//rearSide = pow(2, rearSide);

	//VALUES
	//moveDir -> faceSide -> rearSide
	// 0	  -> 1        -> 3
	// 1	  -> 0		  -> 2
	// 2	  -> 3		  -> 1
	// 3	  -> 2		  -> 0

	//Get states for each tile
	int faceState = faceDirt.GetState();
	int rearState = rearDirt.GetState();

	//Check if something
	//if ((rearState >> faceSide) % 2 == 1) { // IF REARSTATE == xxx1 (moving right)
	if (rearState != 0) {
		int rockCollisions = 0;
		for (int i : rocks) {
			if (Play::IsColliding(Play::GetGameObject(i), Play::GetGameObject(faceDirt.GetID()))) rockCollisions++;
			if (Play::IsColliding(Play::GetGameObject(i), Play::GetGameObject(rearDirt.GetID()))) rockCollisions++;
		}

		if (rockCollisions == 0) {
			//LogMessage(("faceState = " + std::to_string(faceState)).c_str());
			//LogMessage(("rearState = " + std::to_string(rearState)).c_str());
			dirtGrid[rearDirt.GetPos()[0]][rearDirt.GetPos()[1]].SetSides(pow(2, rearSide));
			dirtGrid[faceDirt.GetPos()[0]][faceDirt.GetPos()[1]].SetSides(pow(2, faceSide));
		}
	}
}

static void DigCheck(Dirt& dirt) {
	//headpos may not be needed

	//Initialize position variables
	int gridPos[2] = { dirt.GetPos()[0], dirt.GetPos()[1] };
		//int headPos[2] = { gridPos[0], gridPos[1] };
	int rearPos[2] = { gridPos[0], gridPos[1] };

	//Update value of rearPos
	switch (taizo_GameState.moveDir) {
		case 0:
				//headPos[0] -= 1;
			rearPos[0] += 1;
			break;
		case 1:
				//headPos[1] += 1;
			rearPos[1] -= 1;
			break;
		case 2:
				//headPos[0] += 1;
			rearPos[0] -= 1;
			break;
		case 3:
				//headPos[1] -= 1;
			rearPos[1] += 1;
			break;
	}

	//Read states of each dirt
	int gridState = dirtGrid[gridPos[0]][gridPos[1]].GetState();
		//int headState = dirtGrid[headPos[0]][headPos[1]].GetState();
	int rearState = dirtGrid[rearPos[0]][rearPos[1]].GetState();

	//

	//LogMessage(("gridState = " + std::to_string(gridState)).c_str());
	//LogMessage(("rearState = " + std::to_string(rearState)).c_str());
	//LogMessage("BECOMES");

	//if moveDir == 0
	//gridState wants to become 10
	//if (rearState >> 3) % 2 == 1, gridState = 10
	//else gridState = 8

	//if moveDir == 1
	//gridState wants to become 5
	//if (rearState >> 3) % 2 == 1, gridState = 5
	//else gridState = 4

	//if moveDir == 2
	//gridState wants to become 10
	//if (rearState >> 3) % 2 == 1, gridState = 10
	//else gridState = 2

	//if moveDir == 3
	//gridState wants to become 5
	//if (rearState >> 3) % 2 == 1, gridState = 5
	//else gridState = 1

	int gridStateMod = 0;

	if ((rearState >> 3) % 2 == 1) gridStateMod = 5 + (5 * (taizo_GameState.moveDir % 2));
	else gridStateMod = pow(2, (3 - taizo_GameState.moveDir));

	//for (int i = 0; i < 4; i++) {
	gridState += ((gridState >> (3 - taizo_GameState.moveDir)) % 2 == 0 && (gridStateMod >> (3 - taizo_GameState.moveDir)) % 2 == 1) ? pow(2, (3 - taizo_GameState.moveDir)) : 0;
	//}

	//LogMessage(("gridState = " + std::to_string(gridState)).c_str());
	//LogMessage(("rearState = " + std::to_string(rearState)).c_str());
	//LogMessage("");
	dirtGrid[gridPos[0]][gridPos[1]].SetSides(gridState);
}

static void DirtCollision(Dirt& dirt, int oldPos[2]) {
	GameObject& taizo = Play::GetGameObjectByType(TYPE_PLAYER);
	DigCheck(dirt);
	return;
	//
	taizo_GameState.digging = (dirt.GetSide((taizo_GameState.moveDir + 2) % 4) == 0) ? true : false;
	//LogMessage(("Focus dirt (" + std::to_string(dirt.GetPos()[0]) + ", " + std::to_string(dirt.GetPos()[1]) + ")").c_str());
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
		//LogMessage(("1. Updated dirt (" + std::to_string(dirtPos[0]) + ", " + std::to_string(dirtPos[1]) + ") side " + std::to_string(sideVal)).c_str());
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
		//LogMessage(("2. Updated dirt (" + std::to_string(dirtPos[0]) + ", " + std::to_string(dirtPos[1]) + ") side " + std::to_string(sideVal)).c_str());

		//if sideVal == 
	}
}

static void OnTaizoMove(int oldPos[2]) {
	GameObject& taizo = Play::GetGameObjectByType(TYPE_PLAYER);

	//taizo_GameState.digging = false;
	//for (std::vector<Dirt> i : dirtGrid) {
	//	for (Dirt j : i) {
	//		if (Play::IsColliding(taizo, Play::GetGameObject(j.GetID())) && !taizo_GameState.digging) {
	//			DirtCollision(j, oldPos);
	//		}
	//	}
	//}
	Dirt nDirt = NearestDirt();
	//DirtCollision(nDirt, oldPos);
	DigCheckv2();

	//update to run nearestdirt if there is A SINGLE collision
}

static void UpdateTaizo() {
	GameObject& taizo = Play::GetGameObjectByType(TYPE_PLAYER);
	int oldMoveDir = taizo_GameState.moveDir; 
	int oldCoords[2] = {taizo_GameState.pos[0], taizo_GameState.pos[1]};
	Point2D oldPos = taizo.pos;
	
	if (!Play::KeyDown(VK_SPACE)) {
		taizo_GameState.canHose = true;
		DestroyHose();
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
	}
	else {
		taizo_GameState.moving = false;
		if (taizo_GameState.canHose) {
			if (hoseParts.size() == 0) Hose();
			else HoseAnim();
			//Hose();
			//HoseAnim();
		}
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

	taizo_GameState.timer -= (!taizo_GameState.updateTimer) ? deltaTime : 0;

	taizo_GameState.frameState = ((int)(taizo_GameState.timer * 100) % 2 == 1);
	//LogMessage(("frameState: " + std::to_string(taizo_GameState.frameState) + "/" + std::to_string((int)(taizo_GameState.timer * 100) % 2 == 1)).c_str());
	
	Play::UpdateGameObject(taizo);
	taizo.velocity = { 0, 0 };

	//
	int rockCollisionNum = 0;
	for (int i : rocks) {
		rockCollisionNum += (Play::IsColliding(taizo, Play::GetGameObject(i)));
		//if (Play::IsColliding(taizo, Play::GetGameObject(i))) LogMessage("COLLIDING WITH ROCK");
	}

	if (taizo.pos.x > 184 || taizo.pos.x < 8 || taizo.pos.y > 208 || taizo.pos.y < 32 || rockCollisionNum > 0) {
		taizo.pos = oldPos;
		taizo_GameState.pos[1] = (oldPos.y - 32) / 16;
		taizo_GameState.pos[0] = (oldPos.x - 8) / 16;
		taizo_GameState.moving = false;
	}
	//

	taizo_GameState.pos[0] = (int)((taizo.pos.y + taizo_GameState.massCentre[0] - 32) / 16);
	taizo_GameState.pos[1] = (int)((taizo.pos.x + taizo_GameState.massCentre[1] - 8) / 16);

	if ((int)taizo.pos.x % 16 != 8 && taizo_GameState.moveDir % 2 != 1) {
		taizo.pos = { taizo.pos.x - (((int)taizo.pos.x % 16) - 8), (taizo.pos.y - (int)taizo.pos.y % 16) };
		taizo_GameState.pos[1] = (oldPos.y - 32) / 16;
		taizo_GameState.pos[0] = (oldPos.x - 8) / 16;
		taizo_GameState.moving = false;
	}

	if ((int)taizo.pos.y % 16 != 0 && taizo_GameState.moveDir % 2 != 0) {
		taizo.pos = { taizo.pos.x - (((int)taizo.pos.x % 16) - 8), (taizo.pos.y - (int)taizo.pos.y % 16) };
		taizo_GameState.pos[1] = (oldPos.y - 32) / 16;
		taizo_GameState.pos[0] = (oldPos.x - 8) / 16;
		taizo_GameState.moving = false;
	}

	OnTaizoMove(oldCoords);


	TaizoSprite();
	taizo.spriteId = Play::GetSpriteId(taizo_GameState.sprite.c_str());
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
	enemies.push_back(Enemy(Play::CreateGameObject(type, { x * 16 + 8, y * 16 + 32 }, 8, sprite.c_str()), type)); //maybe 6 maybe 8 idk man
	//Play::CentreMatchingSpriteOrigins(sprite.c_str());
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

static void LevelSetup(bool newGrid) {
	//1. open levelData
	std::ifstream levelDataF("dd_levelData.txt");
	std::string levelData;
	for (int i = 0; i <= roundNo; i++) {
		//LogMessage(levelData.c_str());
		std::getline(levelDataF, levelData);
		
	}
	int pointer = 0;

	//LogMessage(("levelData > " + levelData).c_str());
	
	//2. setup/reset grid
	if (newGrid) SetupGrid();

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

	if (enemy.GetStunned()) {
		bool isStunned = false;
		
		//isStunned = Play::IsColliding(Play::GetGameObject(hoseHitboxId), goEnemy); //HERE!!
		isStunned = enemy.GetStunTimer() > 0;
		if (isStunned) {
			goEnemy.velocity = { 0, 0 };
			if (!Play::IsColliding(Play::GetGameObject(hoseHitboxId), goEnemy)) enemy.StunTimeout();
		}
		else {
			enemy.SetStunned(false);
		}
	}

	if (enemy.GetVelocity(0) != 0) {
		int facing = (enemy.GetVelocity(0) == -1) ? 3 : 1;
		enemy.SetFacing(facing);
	}

	if (!enemy.GetStunned()) {
		int faceMod = (enemy.GetType() == TYPE_POOKA) ? 3 : 6;
		goEnemy.spriteId = (enemy.GetType() == TYPE_POOKA) ? Play::GetSpriteId("pooka_8") : Play::GetSpriteId("fygar_14");
		goEnemy.frame = (((enemy.GetFacing() % 3) + 1) % 2) * faceMod + enemy.GetFrameState();
	}
	else {
		std::string spriteName = (enemy.GetType() == TYPE_POOKA) ? "pookaInflation_8" : "fygarInflation_8";
		goEnemy.spriteId = Play::GetSpriteId(spriteName.c_str());
		goEnemy.frame = ((enemy.GetFacing() - 1) / 2) * 4 + enemy.GetInflationProgress();
	}

	Play::UpdateGameObject(goEnemy);
	goEnemy.velocity = { 0, 0 };

	//check if enemy has moved past target
	int pos[2] = {goEnemy.pos.x, goEnemy.pos.y};
	int axis = enemy.GetAxis();

	if ((enemy.GetTargetPos()[axis] - pos[axis]) * enemy.GetVelocity(axis) <= 0) {
		EnemyPathfind(enemyID);
	}

	if (Play::IsColliding(goEnemy, Play::GetGameObjectByType(TYPE_PLAYER)) && !enemy.GetStunned()) {
		Die();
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
		if (i.GetAlive()) Play::DrawObject(Play::GetGameObject(i.GetID()));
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

	/*
	switch (ch) {
		case '!':
			return 36;
		case '.':
			return 37;
		case '\'':
			return 38;
		case '©':
			return 39;
	}

	if ('0' <= ch && ch <= '9') {
		return int(ch - '0');
	}

	if ('a' <= ch && ch <= 'z') {
		return int(ch - 'a') + 11;
	}
	*/
}

static void DrawWord(std::string str, std::string sprite, int xPos, int yPos, int letterDist) {
	//Utility function used by DrawUI() to convert strings into letter sprites
	std::reverse(str.begin(), str.end());
	for (int i = 0; i < str.length(); i++) {
		int frameNo = ReadLetter(str[i]);
		Play::DrawSprite(sprite.c_str(), { xPos - letterDist * i, yPos }, frameNo);
	}
}

static void DrawUI() {
	//HI-
	DrawWord("hi", "ddTextRed_40", 208, 16, 8);
	Play::DrawLine({ 218, 19 }, { 222, 19 }, Play::cRed);

	//SCORE
	DrawWord("score", "ddTextRed_40", 240, 24, 8);

	//high score number
	DrawWord(std::to_string(highScore), "ddTextWhite_40", 240, 32, 8);

	//1UP
	DrawWord("1up", "ddTextRed_40", 216, 56, 8);

	//player one score number
	DrawWord(std::to_string(score), "ddTextWhite_40", 240, 64, 8);

	//ROUND
	DrawWord("round", "ddTextWhite_40", 232, 200, 8);

	//round number
	DrawWord(std::to_string(roundNo), "ddTextWhite_40", 240, 208, 8);

	//lives
	for (int i = 0; i < lives - 1; i++) {
		Play::DrawSprite(Play::GetSpriteId("taizoLife"), { 208 + (i * 16), 144}, 0);
	}
	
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
	Play::DrawObject(Play::GetGameObjectByType(TYPE_PLAYER));

	//flowers
	DrawFlowers();

	//ui
	DrawUI();

	//debug borders
	//DrawBorders();

	//Play::DrawLine({ 0, 0 }, Play::GetGameObjectByType(TYPE_PLAYER).pos + Point2D(taizo_GameState.massCentre[1], taizo_GameState.massCentre[0]), Play::cMagenta);

	//hose
	std::vector<int> hoseIDs = Play::CollectGameObjectIDsByType(TYPE_HOSE);
	for (int i : hoseIDs) {
		Play::DrawObject(Play::GetGameObject(i));
	}

	Play::PresentDrawingBuffer();
}




//death
static void ResetLevel(bool newGrid) {
	Play::DestroyGameObjectsByType(TYPE_POOKA);
	Play::DestroyGameObjectsByType(TYPE_FYGAR);
	Play::DestroyGameObjectsByType(TYPE_ROCK);
	rocks = { };
	enemies = { };
	LevelSetup(newGrid);
}

static void OnDeath() {
	GameObject& taizo = Play::GetGameObjectByType(TYPE_PLAYER);
	if (deathAnim) {
		if ((int)(timer * 100) < 80) {
			taizo.frame = ((int)(timer * 100) / 20) + (4 * taizo_GameState.moveDir);
			//LogMessage(("frame = " + std::to_string(taizo.frame)).c_str());
		}
		else {
			Play::DestroyGameObject(taizo.GetId());
			lives -= 1;
			//LogMessage(("Lives Decreased to " + std::to_string(lives)).c_str());
			deathAnim = false;
			deathCD = true;
			timer = 0;
		}
	}

	if (deathCD && timer > 3 && lives > 0) {
		ResetLevel(false);
		deathCD = false;
		taizo_GameState.alive = true;
	}

	if (lives == 0) {
		scene = 2;
		timer = 0;
	}
}


//win detect
static void Win() {
	if (timer > 3) {
		GameObject& taizo = Play::GetGameObjectByType(TYPE_PLAYER);
		freezeGame = false;
		roundNo++;
		Play::DestroyGameObject(taizo.GetId());
		ResetLevel(true);
	}
}

static void WinCheck() {
	int aliveCount = 0;
	for (Enemy i : enemies) {
		aliveCount += (i.GetAlive()) ? 1 : 0;
	}
	//LogMessage(("alivecount = " + std::to_string(aliveCount)).c_str());
	if (aliveCount == 0) {
		freezeGame = true;
		timer = 0;
		Win();
	}
}


// The entry point for a PlayBuffer program
void MainGameEntry(PLAY_IGNORE_COMMAND_LINE) {
	HKEY hKey;
	const TCHAR subKey[] = TEXT("SOFTWARE\\cypra\\DigDug");
	const TCHAR valueName[] = TEXT("HighScore");
	DWORD intValue = 0; // Default value if the registry value doesn't exist
	DWORD dataSize = sizeof(intValue);
	DWORD dataType;

	//open or create the registry key
	if (RegCreateKeyEx(HKEY_CURRENT_USER, subKey, 0, NULL, 0, KEY_READ | KEY_WRITE, NULL, &hKey, NULL) == ERROR_SUCCESS) {
		LONG result = RegQueryValueEx(hKey, valueName, NULL, &dataType, (LPBYTE)&intValue, &dataSize);
		if (result == ERROR_SUCCESS && dataType == REG_DWORD) {
			highScore = intValue;
		}
		else if (result == ERROR_FILE_NOT_FOUND || dataType != REG_DWORD) {
			intValue = 10000; //default value
			RegSetValueEx(hKey, valueName, 0, REG_DWORD, (const BYTE*)&intValue, sizeof(intValue));
		}
		RegCloseKey(hKey);
	}

	Play::CreateManager(DISPLAY_WIDTH, DISPLAY_HEIGHT, DISPLAY_SCALE);
}

// Called by PlayBuffer every frame (60 times a second!)
bool MainGameUpdate(float elapsedTime) {
	switch (scene) {
		case 0: {
			timer += elapsedTime;
			Play::ClearDrawingBuffer(Play::cBlack);

			//logo
			Play::DrawSprite(Play::GetSpriteId("logo"), { 48, 16 }, 0);

			//HI-
			DrawWord("hi", "ddTextRed_40", 104, 74, 8);
			Play::DrawLine({ 114, 77 }, { 118, 77 }, Play::cRed);
			//218-222
			//__----__
			//120

			//SCORE
			DrawWord("score", "ddTextRed_40", 152, 74, 8);

			//high score number
			DrawWord(std::to_string(highScore), "ddTextWhite_40", 128 + (std::to_string(highScore).size() * 8) / 2 - 8, 86, 8);

			//title characters
			Play::DrawSprite(Play::GetSpriteId("taizoTitle"), { 30, 116 }, 0);
			Play::DrawSprite(Play::GetSpriteId("pookaTitle"), { 135, 116 }, 0);
			Play::DrawSprite(Play::GetSpriteId("fygarTitle"), { 167, 116 }, 0);

			//PRESS ENTER TO START
			if (((int)timer * 5) % 2 == 0) {
				DrawWord("press", "ddTextWhite_40", 80, 194, 8);
				DrawWord("enter", "ddTextWhite_40", 128, 194, 8);
				DrawWord("to", "ddTextWhite_40", 152, 194, 8);
				DrawWord("start", "ddTextWhite_40", 200, 194, 8);
			}

			//Play::DrawSpriteRotated("ddTextRed_40", { DISPLAY_WIDTH / 2, DISPLAY_HEIGHT / 2 }, 10, 0, 2, 1);

			Play::PresentDrawingBuffer();

			if (Play::KeyDown(VK_RETURN)) {
				scene = 1;
				lives = 3;
				timer = 0;
				score = 0;
				ResetLevel(true);
			}

			break;
		}
		case 1: 
			//if (taizo_GameState.updateTimer) taizo_GameState.timer += elapsedTime;
			taizo_GameState.timer += elapsedTime;
			//oldTimer = timer;
			deltaTime = elapsedTime;
			//LogMessage((std::to_string(timer) + "/" + std::to_string(oldTimer)).c_str());
			timer += elapsedTime;
			hoseTimer += (taizo_GameState.attacking) ? 0 : elapsedTime;
			highScore = (score > highScore) ? score : highScore;
			GetInputs();
			if (taizo_GameState.alive && !freezeGame) {
				UpdateEnemies();
				UpdateTaizo();
				WinCheck();
			}
			else if (taizo_GameState.alive) {
				Win();
			}
			else {
				OnDeath();
			}
			DrawEverything();
			break;
		case 2:
			timer += elapsedTime;
			Play::ClearDrawingBuffer(Play::cBlack);

			//GAME
			//Play::DrawSprite("ddTextRedLarge_40", { 56, 34 }, 16);
			//Play::DrawSprite("ddTextRedLarge_40", { 72, 34 }, 10);
			//Play::DrawSprite("ddTextRedLarge_40", { 88, 34 }, 22);
			//Play::DrawSprite("ddTextRedLarge_40", { 104, 34 }, 14);
			DrawWord("game", "ddTextRedLarge_40", 104, 34, 16);

			//OVER
			Play::DrawSprite("ddTextRedLarge_40", { 135, 34 }, 24);
			Play::DrawSprite("ddTextRedLarge_40", { 151, 34 }, 31);
			Play::DrawSprite("ddTextRedLarge_40", { 167, 34 }, 14);
			Play::DrawSprite("ddTextRedLarge_40", { 183, 34 }, 27);

			//SCORE:
			Play::DrawSprite("ddTextWhiteLarge_40", { 58, 84 }, 28);
			Play::DrawSprite("ddTextWhiteLarge_40", { 74, 84 }, 12);
			Play::DrawSprite("ddTextWhiteLarge_40", { 90, 84 }, 24);
			Play::DrawSprite("ddTextWhiteLarge_40", { 106, 84 }, 27);
			Play::DrawSprite("ddTextWhiteLarge_40", { 122, 84 }, 14);
			Play::DrawLine({ 140, 86 }, { 141, 86 }, Play::cWhite);
			Play::DrawLine({ 140, 87 }, { 141, 87 }, Play::cWhite);
			Play::DrawLine({ 140, 96 }, { 141, 96 }, Play::cWhite);
			Play::DrawLine({ 140, 97 }, { 141, 97 }, Play::cWhite);
			
			//score value
			Play::DrawSprite("ddTextYellowLarge_40", { 183, 102 }, 0);
			Play::DrawSprite("ddTextYellowLarge_40", { 167, 102 }, 0);
			Play::DrawSprite("ddTextYellowLarge_40", { 151, 102 }, 0);
			Play::DrawSprite("ddTextYellowLarge_40", { 135, 102 }, 0);
			Play::DrawSprite("ddTextYellowLarge_40", { 119, 102 }, 1);

			//HIGH-
			Play::DrawSprite("ddTextWhiteLarge_40", { 58, 129 }, 17);
			Play::DrawSprite("ddTextWhiteLarge_40", { 74, 129 }, 18);
			Play::DrawSprite("ddTextWhiteLarge_40", { 90, 129 }, 16);
			Play::DrawSprite("ddTextWhiteLarge_40", { 106, 129 }, 17);
			Play::DrawLine({ 126, 135 }, { 135, 135 }, Play::cWhite);
			Play::DrawLine({ 126, 136 }, { 135, 136 }, Play::cWhite);

			//SCORE:
			Play::DrawSprite("ddTextWhiteLarge_40", { 58, 145 }, 28);
			Play::DrawSprite("ddTextWhiteLarge_40", { 74, 145 }, 12);
			Play::DrawSprite("ddTextWhiteLarge_40", { 90, 145 }, 24);
			Play::DrawSprite("ddTextWhiteLarge_40", { 106, 145 }, 27);
			Play::DrawSprite("ddTextWhiteLarge_40", { 122, 145 }, 14);
			Play::DrawLine({ 140, 147 }, { 141, 147 }, Play::cWhite);
			Play::DrawLine({ 140, 148 }, { 141, 148 }, Play::cWhite);
			Play::DrawLine({ 140, 157 }, { 141, 157 }, Play::cWhite);
			Play::DrawLine({ 140, 158 }, { 141, 158 }, Play::cWhite);

			//high score value
			Play::DrawSprite("ddTextYellowLarge_40", { 183, 163 }, 0);
			Play::DrawSprite("ddTextYellowLarge_40", { 167, 163 }, 0);
			Play::DrawSprite("ddTextYellowLarge_40", { 151, 163 }, 0);
			Play::DrawSprite("ddTextYellowLarge_40", { 135, 163 }, 0);
			Play::DrawSprite("ddTextYellowLarge_40", { 119, 163 }, 1);

			//countdown
			switch (int(timer)) {
				case 0:
					Play::DrawSprite("ddTextRedLarge_40", { 220, 188 }, 5);
					break;
				case 1:
					Play::DrawSprite("ddTextRedLarge_40", { 220, 188 }, 4);
					break;
				case 2:
					Play::DrawSprite("ddTextRedLarge_40", { 220, 188 }, 3);
					break;
				case 3:
					Play::DrawSprite("ddTextRedLarge_40", { 220, 188 }, 2);
					break;
				case 4:
					Play::DrawSprite("ddTextRedLarge_40", { 220, 188 }, 1);
					break;
				case 5:
					Play::DrawSprite("ddTextRedLarge_40", { 220, 188 }, 0);
					break;
				case 6:
					timer = 0;
					scene = 0;
					break;
			}
			
			Play::PresentDrawingBuffer();
	}
	return Play::KeyDown(VK_ESCAPE);
}

// Gets called once when the player quits the game 
int MainGameExit(void) {
	HKEY hKey;
	const TCHAR subKey[] = TEXT("SOFTWARE\\cypra\\DigDug");
	const TCHAR valueName[] = TEXT("HighScore");
	if (RegOpenKeyEx(HKEY_CURRENT_USER, subKey, 0, KEY_WRITE, &hKey) == ERROR_SUCCESS) {
		RegSetValueEx(hKey, valueName, 0, REG_DWORD, (const BYTE*)&highScore, sizeof(highScore));
		RegCloseKey(hKey);
	}

	Play::DestroyManager();
	return PLAY_OK;
}

