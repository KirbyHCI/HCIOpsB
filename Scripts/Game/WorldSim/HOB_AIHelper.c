//! Minimal AI/runtime movement helpers for worldsim responders.
class HOB_AIHelper
{
	static void KeepStationary(IEntity character)
	{
		if (!character)
			return;
		CharacterControllerComponent ctrl = CharacterControllerComponent.Cast(character.FindComponent(CharacterControllerComponent));
		if (ctrl)
			ctrl.SetCanMove(false);
	}

	static void ActivateAI(IEntity entity)
	{
		if (!entity)
			return;
		AIControlComponent ai = AIControlComponent.Cast(entity.FindComponent(AIControlComponent));
		if (ai && !ai.IsAIActivated())
			ai.ActivateAI();
	}

	static void MoveToward(IEntity entity, vector targetPos, float maxStepM = 5.0)
	{
		if (!entity)
			return;
		vector current = entity.GetOrigin();
		vector dir = targetPos - current;
		dir[1] = 0;
		float dist = dir.Length();
		if (dist < 1)
			return;

		dir.Normalize();
		float step = Math.Min(maxStepM, dist);
		vector next = current + (dir * step);
		next[1] = GetGame().GetWorld().GetSurfaceY(next[0], next[2]) + 0.05;
		entity.SetOrigin(next);
	}
}

