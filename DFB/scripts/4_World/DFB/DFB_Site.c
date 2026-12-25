// Looks for the place in the terrain where the whole bunker fits with the most rock on top.
class DFB_SiteFinder
{
	static const float DEPTH = 30;

	//! lowest surface over a rectangle, in world coordinates
	static float MinSurface(float x0, float z0, float x1, float z1, float step)
	{
		float low = 100000;
		for (float x = x0; x <= x1; x += step)
		{
			for (float z = z0; z <= z1; z += step)
				low = Math.Min(low, g_Game.SurfaceY(x, z));
		}
		return low;
	}

	static float FloorFor(float surface)
	{
		return Math.Max(5, surface - DEPTH);
	}

	static void Find(DFB_SiteData site)
	{
		string world;
		g_Game.GetWorldName(world);
		float size = g_Game.GetWorld().GetWorldSize();
		if (size < 1000)
			size = 5120;
		float w = DFB_LayoutData.MAX_X - DFB_LayoutData.MIN_X;
		float h = DFB_LayoutData.MAX_Z - DFB_LayoutData.MIN_Z;
		float margin = 150;

		float bestX = margin;
		float bestZ = margin;
		float best = -1000;
		float x;
		float z;
		float s;
		for (x = margin; x + w < size - margin; x += 100)
		{
			for (z = margin; z + h < size - margin; z += 100)
			{
				s = MinSurface(x, z, x + w, z + h, 45);
				if (s > best)
				{
					best = s;
					bestX = x;
					bestZ = z;
				}
			}
		}
		float cx = bestX;
		float cz = bestZ;
		for (x = Math.Max(margin, cx - 75); x <= cx + 75; x += 25)
		{
			for (z = Math.Max(margin, cz - 75); z <= cz + 75; z += 25)
			{
				if (x + w > size - margin || z + h > size - margin)
					continue;
				s = MinSurface(x, z, x + w, z + h, 15);
				if (s > best - 5 && s > MinSurface(bestX, bestZ, bestX + w, bestZ + h, 15))
				{
					bestX = x;
					bestZ = z;
				}
			}
		}
		best = MinSurface(bestX, bestZ, bestX + w, bestZ + h, 10);
		// the deepest rooms have to stay above sea level
		float level = Math.Max(3 - DFB_LayoutData.MIN_Y, best - DEPTH);
		vector bunker = Vector(bestX - DFB_LayoutData.MIN_X, level, bestZ - DFB_LayoutData.MIN_Z);

		// the intro runs out of everybody's way, under the south-west corner of the map
		float low = MinSurface(120, 120, 200, 220, 10);
		vector intro = Vector(130, FloorFor(low), 130);

		site.world = world;
		site.found = 1;
		site.bunker = DFB_SiteData.ToArray(bunker);
		site.intro = DFB_SiteData.ToArray(intro);
		FindExit(site, bestX, bestZ, w, h);
		Print("[DFB] bunker at " + bunker.ToString() + ", rock above the highest ceiling: " + (best - bunker[1] - DFB_LayoutData.MAX_Y).ToString() + " m");
	}

	//! gentle slope a little way off the bunker for the surface hatch
	protected static void FindExit(DFB_SiteData site, float bx, float bz, float w, float h)
	{
		float size = g_Game.GetWorld().GetWorldSize();
		vector best = Vector(bx + w * 0.5, g_Game.SurfaceY(bx + w * 0.5, bz + h * 0.5), bz + h * 0.5);
		float bestScore = 1000;
		float bestYaw = 0;
		for (float r = 0; r <= 500; r += 25)
		{
			for (float a = 0; a < 360; a += 15)
			{
				float x = bx + w * 0.5 + Math.Sin(a * Math.DEG2RAD) * r;
				float z = bz + h * 0.5 + Math.Cos(a * Math.DEG2RAD) * r;
				if (x < 60 || z < 60 || x > size - 60 || z > size - 60 || g_Game.SurfaceIsSea(x, z))
					continue;
				float y = g_Game.SurfaceY(x, z);
				float gx = (g_Game.SurfaceY(x + 4, z) - g_Game.SurfaceY(x - 4, z)) / 8;
				float gz = (g_Game.SurfaceY(x, z + 4) - g_Game.SurfaceY(x, z - 4)) / 8;
				float slope = Math.Sqrt(gx * gx + gz * gz);
				// some slope is wanted, the hatch is a portal in a hillside
				float score = Math.AbsFloat(slope - 0.22) + r / 1500;
				if (score < bestScore)
				{
					bestScore = score;
					best = Vector(x, y, z);
					vector down = Vector(-gx, 0, -gz);
					if (slope > 0.01)
						bestYaw = down.VectorToAngles()[0];
				}
			}
		}
		site.surfaceExit = DFB_SiteData.ToArray(best);
		site.surfaceExitYaw = bestYaw;
	}
}
