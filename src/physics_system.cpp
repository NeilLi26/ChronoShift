// internal
#include "physics_system.hpp"
#include "world_init.hpp"
#include <iostream>

// Returns the local bounding coordinates scaled by the current size of the entity
vec2 get_bounding_box(const AABBCollider& motion)
{
	// abs is to avoid negative scale due to the facing direction.
	return { abs(motion.scale.x), abs(motion.scale.y) };
}

// This is a SUPER APPROXIMATE check that puts a circle around the bounding boxes and sees
// if the center point of either object is inside the other's bounding-box-circle. You can
// surely implement a more accurate detection
bool collides(const AABBCollider& position1, const AABBCollider& position2)
{
	vec2 half_size1 = get_bounding_box(position1) / 2.0f;
	vec2 half_size2 = get_bounding_box(position2) / 2.0f;
	vec2 min1 = position1.position + position1.positionOffset - half_size1;
	vec2 max1 = position1.position + position1.positionOffset + half_size1;
	vec2 min2 = position2.position + position2.positionOffset - half_size2;
	vec2 max2 = position2.position + position2.positionOffset + half_size2;

	// horizontal overlap?
	if (max1.x < min2.x || min1.x > max2.x) return false;
	// vertical overlap?
	if (max1.y < min2.y || min1.y > max2.y) return false;
	return true;
}

//https://www.geeksforgeeks.org/check-if-two-given-line-segments-intersect/
// Function to check the orientation of the triplet (p, q, r)
// 0 -> Collinear, 1 -> Clockwise, 2 -> Counterclockwise
int orientation(vec2 p, vec2 q, vec2 r) {
	int val = (q.y - p.y) * (r.x - q.x) - (q.x - p.x) * (r.y - q.y);
	if (val == 0) return 0;  // Collinear
	return (val > 0) ? 1 : 2; // Clockwise or Counterclockwise
}

//https://www.geeksforgeeks.org/check-if-two-given-line-segments-intersect/
// Function to check if point q lies on segment pr
bool onSegment(vec2 p, vec2 q, vec2 r) {
	return (q.x <= std::max(p.x, r.x) && q.x >= std::min(p.x, r.x) &&
		q.y <= std::max(p.y, r.y) && q.y >= std::min(p.y, r.y));
}

//https://www.geeksforgeeks.org/check-if-two-given-line-segments-intersect/
// Function to check if two segments (p1, q1) and (p2, q2) intersect
bool doIntersect(vec2 p1, vec2 q1, vec2 p2, vec2 q2) {
	int o1 = orientation(p1, q1, p2);
	int o2 = orientation(p1, q1, q2);
	int o3 = orientation(p2, q2, p1);
	int o4 = orientation(p2, q2, q1);

	// General case: If orientations are different, the lines intersect
	if (o1 != o2 && o3 != o4)
		return true;

	// Special cases: Collinear points and one lies on the segment
	if (o1 == 0 && onSegment(p1, p2, q1)) return true;
	if (o2 == 0 && onSegment(p1, q2, q1)) return true;
	if (o3 == 0 && onSegment(p2, p1, q2)) return true;
	if (o4 == 0 && onSegment(p2, q1, q2)) return true;

	return false;
}

// mesh collision detection
bool meshCollides(const PlayerOctagonCollider& position1, const AABBCollider& position2)
{
	// check if any vertex of the player is inside tile/cart
	for (vec2 vertex : position1.boundingPoints) {
		//// top 
		//if (doIntersect(vertex, position1.AttachedPosition,
		//	vec2(position2.position.x - position2.scale.x / 2, position2.position.y - position2.scale.y / 2),
		//	vec2(position2.position.x + position2.scale.x / 2, position2.position.y - position2.scale.y / 2)) ||
		//// left
		//	doIntersect(vertex, position1.AttachedPosition,
		//		vec2(position2.position.x - position2.scale.x / 2, position2.position.y - position2.scale.y / 2),
		//		vec2(position2.position.x - position2.scale.x / 2, position2.position.y + position2.scale.y / 2)) ||
		//// right
		//	doIntersect(vertex, position1.AttachedPosition,
		//		vec2(position2.position.x + position2.scale.x / 2, position2.position.y - position2.scale.y / 2),
		//		vec2(position2.position.x + position2.scale.x / 2, position2.position.y + position2.scale.y / 2)) ||
		//// bottom
		//	doIntersect(vertex, position1.AttachedPosition,
		//		vec2(position2.position.x - position2.scale.x / 2, position2.position.y + position2.scale.y / 2),
		//		vec2(position2.position.x + position2.scale.x / 2, position2.position.y + position2.scale.y / 2))			
		//	) {

		//	std::cout << "mesh collision" << std::endl;
		//	return true;
		//}

		float scale = 2.01f;
		//std::cout << "player position: " << position1.AttachedPosition.x << ", " << position1.AttachedPosition.y << std::endl;

		// top 
		if (doIntersect(vertex + position1.AttachedPosition, position1.AttachedPosition,
			vec2(position2.position.x - position2.scale.x / scale, position2.position.y - position2.scale.y / scale),
			vec2(position2.position.x + position2.scale.x / scale, position2.position.y - position2.scale.y / scale))) {
			//std::cout << "top mesh collision" << std::endl;
			return true;
		}
			// left
		if (doIntersect(vertex + position1.AttachedPosition, position1.AttachedPosition,
			vec2(position2.position.x - position2.scale.x / scale, position2.position.y - position2.scale.y / scale),
			vec2(position2.position.x - position2.scale.x / scale, position2.position.y + position2.scale.y / scale))) {
			//std::cout << "left mesh collision" << std::endl;
			return true;
		}
			// right
		if (doIntersect(vertex + position1.AttachedPosition, position1.AttachedPosition,
			vec2(position2.position.x + position2.scale.x / scale, position2.position.y - position2.scale.y / scale),
			vec2(position2.position.x + position2.scale.x / scale, position2.position.y + position2.scale.y / scale)) ){
			//std::cout << "right mesh collision" << std::endl;
			return true;
		} 
			// bottom
		if (doIntersect(vertex + position1.AttachedPosition, position1.AttachedPosition,
			vec2(position2.position.x - position2.scale.x / scale, position2.position.y + position2.scale.y / scale),
			vec2(position2.position.x + position2.scale.x / scale, position2.position.y + position2.scale.y / scale)) ){
			//std::cout << "bot mesh collision" << std::endl;
			return true;
		}
		

			
	}
	//std::cout << "no mesh collision" << std::endl;

	return false;
}

// apply gravity to all entities that have a gravity component 
void handleGravity(float step_seconds) {
	for (auto& gravityEntity : registry.gravity.entities) {
		Gravity& gravityComponent = registry.gravity.get(gravityEntity);
		CollisionState& coll = registry.collisionStates.get(gravityEntity);

		if (!coll.bot)
		{
			if (registry.movements.has(gravityEntity)) {
				Position& p = registry.positions.get(gravityEntity);
				if (p.position.x >= 0.0f && p.position.x <= WINDOW_WIDTH_PX)
				{
					Movement& movement = registry.movements.get(gravityEntity);

					movement.velocity.y += GRAVITY * step_seconds;
				}
				//std::cout << "falling at speed: " << movement.velocity.y << std::endl;
			}
		}
	}
}

void PhysicsSystem::step(float elapsed_ms)
{
	float step_seconds = elapsed_ms / 1000.f;
	// Move each entity that has motion (invaders, projectiles, and even towers [they have 0 for velocity])
	// based on how much time has passed, this is to (partially) avoid
	// having entities move at different speed based on the machine.
	auto& position_registry = registry.positions;
	auto& movement_registry = registry.movements;
	auto& aabb_collision_registry = registry.aabbColliders;
	auto& vents_registry = registry.vents;
	auto& moving_platform_registry = registry.movingPlatforms;
	auto& carts_registry = registry.carts;

	// Player Data
	Entity& PlayerEntity = registry.players.entities[0];
	Position& PlayerPosition = position_registry.get(PlayerEntity);

	for(uint i = 0; i< movement_registry.size(); i++)
	{
		Movement& movement = movement_registry.components[i];
		Entity entity = movement_registry.entities[i];
		Position& position = position_registry.get(entity);

		position.position += step_seconds * movement.velocity;

		if (aabb_collision_registry.has(entity))
		{
			aabb_collision_registry.get(entity).position = position.position;
		}
	}

	// checking for vent physics
	if (!registry.GlobalWorldCheck.components[0].InFuture)
	{
		for (uint i = 0; i < vents_registry.size(); i++)
		{
			VentTiles& vt = vents_registry.components[i];
			bool blocked = false;

			for (uint j = 0; j < movement_registry.size(); j++)
			{
				Entity entity = movement_registry.entities[j];
				Position& position = position_registry.get(entity);
				AABBCollider& collider = aabb_collision_registry.get(entity);
				vec2& calculatedPosition = position.position + collider.positionOffset;

				if (vt.VentDir.x == 0 && std::abs(calculatedPosition.x - vt.VentStart.x) < GRID_CELL_WIDTH_PX * 0.5f
					&& 0 < vt.VentDir.y * (vt.VentStart.y + 0.5f * GRID_CELL_HEIGHT_PX - calculatedPosition.y) && 0 < (vt.blockedLength - std::abs(calculatedPosition.y - vt.VentStart.y)))
				{
					if (registry.players.has(entity) && !(vt.VentDir.y < 0 && registry.players.components[0].isOnGround == true))
					{
						Movement& move = movement_registry.components[j];
						CollisionState& coll = registry.collisionStates.get(entity);

						if (move.velocity.y > 2.5f * JUMP_STRENGTH)
						{
							move.velocity.y += -3.0f * GRAVITY * step_seconds * vt.VentDir.y;
							//std::cout << "rising at speed: " << move.velocity.y << std::endl;
						}
						else 
						{
							move.velocity.y = 2.5f * JUMP_STRENGTH * vt.VentDir.y;
							//std::cout << "rising at max speed: " << move.velocity.y << std::endl;
						}
					}
					else
					{
						blocked = true;
						vt.blockedLength = std::min(vt.blockedLength, std::abs(calculatedPosition.y - vt.VentStart.y + GRID_CELL_HEIGHT_PX * 0.5f));
					}
				}
				//else if (vt.VentDir.y == 0 && std::abs(calculatedPosition.y - vt.VentStart.y) < GRID_CELL_HEIGHT_PX * 0.5f
				//	&& 0 < vt.VentDir.x * (vt.VentStart.x + 0.5f * GRID_CELL_WIDTH_PX - calculatedPosition.x) && 0 > vt.VentDir.x * (vt.blockedLength - std::abs(calculatedPosition.x - vt.VentStart.x + 0.5f * GRID_CELL_HEIGHT_PX)))
				//{
				//	if (registry.players.has(entity))
				//	{
				//		Movement& move = movement_registry.components[j];
				//		CollisionState& coll = registry.collisionStates.get(entity);

				//		if (move.velocity.x > 1.5f * JUMP_STRENGTH)
				//		{
				//			move.velocity.x += -3.0f * GRAVITY * step_seconds * vt.VentDir.x;
				//			//std::cout << "rising at speed: " << move.velocity.y << std::endl;
				//		}
				//		else
				//		{
				//			move.velocity.x = 1.5f * JUMP_STRENGTH * vt.VentDir.x;
				//			//std::cout << "rising at max speed: " << move.velocity.y << std::endl;
				//		}
				//	}
				//	else
				//	{
				//		blocked = true;
				//		vt.blockedLength = std::min(vt.blockedLength, std::abs(calculatedPosition.x - vt.VentStart.x));
				//	}
				//}
			}
			
			// if the player gets blocked
			if (!blocked)
			{
				if (vt.VentDir.x == 0)
				{
					vt.blockedLength = (vt.VentLength + 0.5) * GRID_CELL_HEIGHT_PX;
				}
				else
				{
					vt.blockedLength = (vt.VentLength - 0.5) * GRID_CELL_WIDTH_PX;
				}
			}
		}
	}

	// check for collisions between all moving entities
	for(uint i = 0; i < movement_registry.components.size(); i++)
	{
		Entity entity_i = movement_registry.entities[i];
		AABBCollider& position_i = aabb_collision_registry.get(entity_i);
		
		// note starting j at i+1 to compare all (i,j) pairs only once (and to not compare with itself)
		for(uint j = 0; j < aabb_collision_registry.components.size(); j++)
		{
			Entity entity_j = aabb_collision_registry.entities[j];

			// making sure we are not checking ourselves
			if (entity_j == entity_i)
				continue;

			// moving platforms get calculated afterwards
			if (registry.movingPlatforms.has(entity_j))
				continue;

			AABBCollider& position_j = aabb_collision_registry.components[j];

			// mesh collision
			if (registry.players.has(entity_i)) {
				PlayerOctagonCollider& position_i = registry.octColliders.get(entity_i);
				position_i.AttachedPosition = registry.positions.get(entity_i).position;

				// checking for collisions in same world
				if ((registry.GlobalWorldCheck.components[0].InFuture == registry.FutureWorldElements.has(entity_j) || 
					movement_registry.has(entity_j)) && meshCollides(position_i, position_j))
				{
					if (!registry.players.has(entity_j))
					{
						registry.collisions.emplace_with_duplicates(entity_j, entity_i);
					}
				}
				continue;
			}

			// mesh collision
			if (registry.players.has(entity_j)) {
				PlayerOctagonCollider& position_j = registry.octColliders.get(entity_j);
				position_j.AttachedPosition = registry.positions.get(entity_j).position;

				// checking for collisions in same world
				if ((registry.GlobalWorldCheck.components[0].InFuture == registry.FutureWorldElements.has(entity_i) ||
					movement_registry.has(entity_i)) && meshCollides(position_j, position_i))
				{
					if (!registry.players.has(entity_i))
					{
						registry.collisions.emplace_with_duplicates(entity_i, entity_j);
					}
				}
				continue;
			}

			 //checking for collisions in same world
			if ((registry.GlobalWorldCheck.components[0].InFuture == registry.FutureWorldElements.has(entity_j) || movement_registry.has(entity_j)) && collides(position_i, position_j))
			{
				if (!registry.players.has(entity_j))
				{ 
					registry.collisions.emplace_with_duplicates(entity_j, entity_i);
				}
			}
		}
	}

	// moving platform collisions are handled last
	for (int j = 0; j < moving_platform_registry.size(); j++)
	{
		Entity entity_j = moving_platform_registry.entities[j];
		AABBCollider& position_j = aabb_collision_registry.get(entity_j);

		for (uint i = 0; i < movement_registry.components.size(); i++)
		{
			Entity entity_i = movement_registry.entities[i];
			AABBCollider& position_i = aabb_collision_registry.get(entity_i);
			// mesh collision
			if (registry.players.has(entity_i)) {
				PlayerOctagonCollider& position_i = registry.octColliders.get(entity_i);
				position_i.AttachedPosition = registry.positions.get(entity_i).position;

				// checking for collisions in same world
				if ((registry.GlobalWorldCheck.components[0].InFuture == registry.FutureWorldElements.has(entity_j) ||
					movement_registry.has(entity_j)) && meshCollides(position_i, position_j))
				{
					if (!registry.players.has(entity_j))
					{
						registry.collisions.emplace_with_duplicates(entity_j, entity_i);
					}
				}
				continue;
			}

			//checking for collisions in same world
			if ((registry.GlobalWorldCheck.components[0].InFuture == registry.FutureWorldElements.has(entity_j) || movement_registry.has(entity_j)) && collides(position_i, position_j))
			{
				if (!registry.players.has(entity_j))
				{
					registry.collisions.emplace_with_duplicates(entity_j, entity_i);
				}
			}
		}
	}

	handleGravity(step_seconds);

	
	// player has reached the floor, reset jump
	if (PlayerPosition.position.y > (WINDOW_HEIGHT_PX - Player_BB_HEIGHT / 2)) {
		registry.players.get(PlayerEntity).isOnGround = true;
		Movement& playerMovements = registry.movements.get(PlayerEntity);
	}
}