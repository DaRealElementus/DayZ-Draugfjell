class DFB_RecipeBase extends RecipeBase
{
	protected void Setup(string title, string first, string second, string result)
	{
		m_Name = title;
		m_IsInstaRecipe = false;
		m_AnimationLength = 1.5;
		m_Specialty = 0;
		for (int i = 0; i < 2; i++)
		{
			m_MinDamageIngredient[i] = -1;
			m_MaxDamageIngredient[i] = -1;
			m_MinQuantityIngredient[i] = -1;
			m_MaxQuantityIngredient[i] = -1;
			m_IngredientAddHealth[i] = 0;
			m_IngredientSetHealth[i] = -1;
			m_IngredientAddQuantity[i] = 0;
			m_IngredientDestroy[i] = true;
			m_IngredientUseSoftSkills[i] = false;
		}
		InsertIngredient(0, first);
		InsertIngredient(1, second);
		AddResult(result);
		m_ResultSetFullQuantity[0] = false;
		m_ResultSetQuantity[0] = -1;
		m_ResultSetHealth[0] = -1;
		m_ResultInheritsHealth[0] = -1;
		m_ResultInheritsColor[0] = -1;
		m_ResultToInventory[0] = -1;
		m_ResultUseSoftSkills[0] = false;
		m_ResultReplacesIngredient[0] = -1;
	}

	override bool CanDo(ItemBase ingredients[], PlayerBase player)
	{
		return true;
	}
}

class DFB_CraftRotor extends DFB_RecipeBase
{
	override void Init()
	{
		Setup("Assemble turbine rotor", "DFB_TurbineShaft", "DFB_TurbineBlades", "DFB_TurbineRotor");
	}
}

class DFB_CraftKeycard extends DFB_RecipeBase
{
	override void Init()
	{
		Setup("Bond biomarker to keycard", "DFB_KeycardBlank", "DFB_BioMarker", "DFB_KeycardRaw");
	}
}

modded class PluginRecipesManagerBase
{
	override void RegisterRecipies()
	{
		super.RegisterRecipies();
		RegisterRecipe(new DFB_CraftRotor);
		RegisterRecipe(new DFB_CraftKeycard);
	}
}
