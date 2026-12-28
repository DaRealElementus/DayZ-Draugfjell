// What is left of Project Draug: the papers on the walls. None of them is needed to get out.
// One line of text is one line on the paper, 56 characters at most.
class DFB_Files
{
	static const int LINES = 24;

	protected static void Add(array<string> page, string line)
	{
		page.Insert(line);
	}

	//! the first line is the heading. The last file is a list, and `names` stand at the end of it
	static void Page(int file, array<string> names, array<string> page)
	{
		switch (file)
		{
			case 0:
				Add(page, "PROJECT DRAUG - SUBJECT INTAKE");
				Add(page, "Medical wing. Keep out of the common rooms.");
				Add(page, "");
				Add(page, "The council asks what the injections are for. Answer:");
				Add(page, "vitamins. The mountain has no sun.");
				Add(page, "");
				Add(page, "DOSE 1   does not sleep, does not get lost.");
				Add(page, "         Implant, left temple. Hears the others.");
				Add(page, "DOSE 2   heals. Bones first.");
				Add(page, "DOSE 3   sees without light.");
				Add(page, "DOSE 4   strength. One arm at a time.");
				Add(page, "");
				Add(page, "The first forty were given dose 1 only. They were");
				Add(page, "standing in the hall every morning, all forty, facing");
				Add(page, "the same way. They walked when we asked them to.");
				Add(page, "They walked when we did not.");
				Add(page, "");
				Add(page, "In the old stories a draug is a dead man who will not");
				Add(page, "lie down. Somebody painted it on the door.");
				break;
			case 1:
				Add(page, "PAGE FROM A NOTEBOOK");
				Add(page, "Found behind a bunk.");
				Add(page, "");
				Add(page, "Day 9. Eirik came back from Medical. He is well, he");
				Add(page, "says. He does not sleep any more and he does not mind.");
				Add(page, "");
				Add(page, "Day 12. He knows where I am when I am behind him.");
				Add(page, "");
				Add(page, "Day 15. The healing one. He showed me his hand, where");
				Add(page, "the saw had been. It was only bone, and it moved.");
				Add(page, "He was proud of it.");
				Add(page, "");
				Add(page, "Day 21. The skin does not grow back. The rest does.");
				Add(page, "It rattles when he turns over. He never turned over");
				Add(page, "before, he stood. Now he lies down so that we think");
				Add(page, "he is asleep.");
				Add(page, "");
				Add(page, "Day 22. The soldiers took him to the garrison.");
				Add(page, "He was not the only one who rattled.");
				break;
			case 2:
				Add(page, "ISSUE NOTE - NIGHT EYE (DOSE 3)");
				Add(page, "Ordnance, garrison. Locker key: Armory circuit.");
				Add(page, "");
				Add(page, "One dose for every man on the night watch.");
				Add(page, "");
				Add(page, "- It works like a lid behind the lid. Open it, close it.");
				Add(page, "- STAND STILL. The picture grows. Walk and it goes.");
				Add(page, "- What lives, burns. What is red, they can see.");
				Add(page, "- NO LAMPS. A torch, a lit room or a muzzle flash");
				Add(page, "  while it is open is like looking into the sun.");
				Add(page, "- It makes no sound and gives no light. Nobody");
				Add(page, "  will know that you are looking at them.");
				Add(page, "");
				Add(page, "Goggles are withdrawn. They were seen.");
				Add(page, "");
				Add(page, "Whoever asks for a second dose is to be reported.");
				Add(page, "They all ask for a second dose.");
				break;
			case 3:
				Add(page, "SECURITY - LOST SIGNAL");
				Add(page, "Watch officer's log.");
				Add(page, "");
				Add(page, "03:10  Implant 17 does not switch off. Subject was");
				Add(page, "       declared dead on Tuesday.");
				Add(page, "03:25  17 is moving. Nobody on the camera.");
				Add(page, "03:40  Two men sent to the corridor. They stood next");
				Add(page, "       to it. They did not see it. Their own implants");
				Add(page, "       were screaming.");
				Add(page, "04:05  Dr. Hauge: 'It is sending with everything it");
				Add(page, "       has. It has stopped being anything else.'");
				Add(page, "");
				Add(page, "ORDER  No pulse is to be sent in rooms where the");
				Add(page, "       implant crackles. It leaves you alone until it");
				Add(page, "       is touched. The pulse touches it.");
				Add(page, "");
				Add(page, "There are five more of them now.");
				break;
			case 4:
				Add(page, "LETTER, NEVER SENT");
				Add(page, "Officers' quarters.");
				Add(page, "");
				Add(page, "Ingrid,");
				Add(page, "");
				Add(page, "I have taken all of it. Somebody had to know what we do");
				Add(page, "to them, and I could not order a man to do it twice.");
				Add(page, "");
				Add(page, "I do not sleep. I see you in the dark, quite clearly.");
				Add(page, "The others lost themselves within a week. I have not.");
				Add(page, "The doctors do not know why. I think it is because I");
				Add(page, "am the one who gives the orders. They listen, you see.");
				Add(page, "They turn their heads when I come in.");
				Add(page, "");
				Add(page, "The men are afraid of me. They built a room for me at");
				Add(page, "the end of the range and I went in by myself, so that");
				Add(page, "nobody would have to be brave.");
				Add(page, "");
				Add(page, "The key is round my neck. They forgot to take it.");
				break;
			case 5:
				Add(page, "TEST CHAMBER - STANDING ORDERS");
				Add(page, "Range, west end.");
				Add(page, "");
				Add(page, "1  The chamber stays shut. The colonel is not dead and");
				Add(page, "   he is not one of them. He is the only one of all");
				Add(page, "   subjects who kept his mind. That is the danger.");
				Add(page, "");
				Add(page, "2  He has the device with him. We asked for it back.");
				Add(page, "");
				Add(page, "   THE LEASH. Eight charges.");
				Add(page, "   The common ones do as they are told, half a minute,");
				Add(page, "   a handful at a time.");
				Add(page, "   The changed ones: one of them, a quarter minute.");
				Add(page, "   What lies in Lab B only stops for a moment.");
				Add(page, "   The silent ones do NOT obey. Never point it at them.");
				Add(page, "   Aimed at a man it burns out his implant for a while.");
				Add(page, "");
				Add(page, "3  Every charge he spends on you is one less.");
				Add(page, "");
				Add(page, "4  If he must be let out: first get behind something.");
				break;
			case 6:
				Add(page, "LAB A - DOSE 3, SECOND ADMINISTRATION");
				Add(page, "Observation.");
				Add(page, "");
				Add(page, "Hour 2    Subject sees through the blindfold.");
				Add(page, "Hour 9    Subject asks for the lamps to be put out.");
				Add(page, "Hour 20   Subject no longer stands. It is faster on");
				Add(page, "          the wall, it says. It is right.");
				Add(page, "Hour 31   Arms and legs keep growing. They branch.");
				Add(page, "Hour 40   It has no use for its eyes now and has");
				Add(page, "          grown over them. The skin gives a green");
				Add(page, "          light. We do not know whom it is for.");
				Add(page, "Hour 44   The lamps are out in the whole wing. They");
				Add(page, "          asked us to, all of them, at once.");
				Add(page, "");
				Add(page, "The strength dose behaves the same way. It does not");
				Add(page, "stop at the arm. Doors have been widened.");
				break;
			case 7:
				Add(page, "LAB B - ALL DOSES, ONE BODY");
				Add(page, "");
				Add(page, "");
				Add(page, "It was meant to be the last one. Every dose in a single");
				Add(page, "body, so that they would hold each other back.");
				Add(page, "It does not sleep, it does not die and it does not stop.");
				Add(page, "It remembers how to call for help. Do not go in.");
				Add(page, "");
				Add(page, "SUBJECTS, and what the implant says");
				Add(page, "  001 - 040   first series: obey");
				Add(page, "  041         HAUGE, Dr.: lost");
				Add(page, "  042         THE COLONEL: own mind");
				Listed(names, page);
				break;
		}
	}

	protected static void Listed(array<string> names, array<string> page)
	{
		int number = 43;
		foreach (string name : names)
		{
			if (page.Count() >= LINES - 1)
				break;
			if (name.Length() > 26)
				name = name.Substring(0, 26);
			Add(page, "  0" + number.ToString() + "         " + name + ": not yet");
			number++;
		}
		Add(page, "The ink of the last lines is still wet.");
	}
}
