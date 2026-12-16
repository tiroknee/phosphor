# Sound Rescue

[Open PHOSPHOR](https://tiroknee.github.io/phosphor/), type **RESCUE** at the clock and press **Enter**. For a first flight, choose **1 Free Play** and press **Enter**.

## First flight

Lift off with **W**. Fly west with **A**, east with **D**, and descend with **S**. Hold either **Shift** key while flying horizontally for extra speed and a steeper forward lean. Release the movement keys to coast into a hover. Hold **Space** to lower the basket near a waving swimmer. Release it to reel them in. Sudden changes in speed swing the basket.

Carry up to six people. Deliver them to one of the two hospitals, **Seattle** in the east or **Suquamish** in the west. Eagle Harbor is a scenic stop with no helipad. The display points toward the nearest station. Fly above the rooftop, slow down over **H** and descend with **S** to unload. Passengers run to the rooftop shelter one at a time. Each counts as rescued when they reach the door. Takeoff unlocks when everyone is safe. Free Play automatically repeats the original sortie after all 24 people reach shelter.

**Esc** pauses. Losing window focus or leaving the controls idle for a minute also pauses play. Press **Enter** to resume a paused flight or retry after a mission ends. From either screen, **M** ends the current mission and opens mode selection. **Esc** returns to the clock.

## Starting from the clock

At the clock’s blinking **>** prompt, type **RESCUE** and press **Enter**. Incorrect entries shake briefly and clear. **Backspace** edits the command and **Esc** cancels it. The prompt clears after 10 seconds of inactivity. The same command also works from the **Space** menu. For a windowed desktop session, run `make build/phosphor` followed by `./build/phosphor --window --no-gpio --rescue`.

Choose **1 Free Play** or **2 Arcade** with the number keys or **W/S**, then press **Enter**. Free Play lets you practice without crashes or countdowns. An Arcade **mission** consists of **sorties**, each with 24 people to rescue. One crash or three lost survivors ends your mission. Only people who reach a hospital count as rescued.

## Flying and landing

With someone on the line, fly at normal speed in one direction for a second before holding **Shift**. The **STEADY** prompt means you can boost in that direction. Boosting too soon or reversing abruptly, even at normal speed, can fling the rider off. Coast to a hover before turning. Watch for the splash and give them a second to resurface at their new spot. You can pick them up again without penalty. Once the **ABOARD** count rises, both boosting and reversing are safe.

In Arcade, keep the chopper clear of the water and rescue vessels. The Agate Pass Bridge, distant buildings and cargo ship are scenery. You can fly in front of the bridge at any altitude. The basket can safely enter the water. To land, retract the basket, center over **H**, stop moving sideways and tap **S**. If you see **SLOW DOWN**, release the controls before touchdown. A hard landing or striking the hospital ends the mission.

Watch for bright gulls flying low and V formations of geese higher up. They always enter from offscreen and keep crossing the map even when you fly out of sight. In **Arcade**, change altitude to avoid a bird strike. Only the chopper is vulnerable. In **Free Play**, birds scatter and regroup, so you can turn around and follow them.

## Route and rescue sites

The twelve-screen route compresses the trip from Seattle past Discovery Park, across Puget Sound to Eagle Harbor, then north along Bainbridge Island through Agate Pass to Suquamish. Watch for orcas offshore. On the first sortie, look for the burning fishing boat near the bridge.

Fly west from Seattle to find ten solo swimmers and four group rescues. Look for waving arms and watch the prompts below the water.

In both modes, occupied rafts, fishing boats and ferries signal with a flare when visible, repeating every 14 seconds while people wait on deck. Flares are harmless. The fishing boat keeps sinking offscreen. In Arcade, crew members keep their remaining time when they jump. Their timers pause until they resurface.

| Rescue | People | Approach |
| --- | ---: | --- |
| Capsized sailboat | 2 | Check the water on both sides of the overturned hull. |
| Drifting raft | 2 | Center the basket on one rider as the raft drifts by. |
| Burning fishing boat | 2 | Match the boat’s speed or hover near a turning point. After 30 seconds in play from first sight, the boat stops and the remaining crew jump from opposite sides. The boat sinks by 40 seconds. You can still rescue both swimmers for the group bonus. |
| Sinking ferry | 8 | The ferry sinks over 60 seconds of play from first sight, even offscreen. At 45 seconds the deck goes underwater. Remaining passengers float where they were and can still be rescued. |

## Arcade scoring and high scores

**Arcade scoring** awards 100 points per person who reaches shelter, plus one point per second showing on their timer when caught. Untimed pickups earn the base points. Deliver everyone from a wreck, raft, fishing boat or ferry for another 250 points, even across multiple trips. Your score carries over between sorties. Night sorties (5, 11, 17 and so on) add **25%** to all points earned that sortie, including time, group and Perfect Sortie bonuses. Lighting previews never change scoring.

**LEFT** counts people still waiting for pickup. When all 24 are accounted for and the last passenger reaches shelter, **Sortie Complete** shows your results. Rescue all 24 for a **Perfect Sortie** worth **1,000 extra points** or **1,250 at night**. Press **Enter** to continue from the nearest hospital with one loss forgiven, or **Esc** to end the mission and enter a qualifying score.

Press **Tab** on mode selection or the mission summary to see the local top five. When you qualify, type three letters, use **Backspace** to edit, then **Enter** to save or **Esc** to skip. In the browser, scores use local storage when available. On the Pi, scores live beside the clock settings in `rescue-scores`. Earlier entries win ties.

## Sorties and weather

**Arcade sorties** begin with the original route. Sortie 2 randomizes rescue sites. Bird traffic increases at Sorties 3 and 9. Sortie 7 allows three simultaneous emergencies. Sortie 8 puts one swimmer near the ferry, and Sortie 13 adds a swimmer on the other side. Twilight, night and sunrise retain the previous sortie’s challenges without adding new ones.

Each Arcade sortie has its own sky. Daylight, late afternoon, sunset, twilight, night and sunrise repeat every six sorties. In low light, an automatic searchlight follows the swinging basket. At night, sweep it across the water and decks to spot survivors. Waving arms, ripples and distress warnings are barely visible outside the beam. Watch for blinking navigation lights, lit hospital pads and glowing distress flares. Free Play starts with its original clear dusk sky.

**Arcade weather** starts clear, with rain on Sortie 2 and eastward wind on Sortie 3. Starting at Sortie 7, the three brighter stages cycle through calm fog, rain blowing west and a thunderstorm blowing east. Twilight, night and sunrise stay clear. The forecast appears between sorties. Weather is simulated locally.

Wind pushes the chopper and basket, adds chop to the water and slants the rain in the direction shown on the HUD. Tap the opposite movement key to correct drift. Fog always has calm air. Flares glow through the fog without revealing nearby people or vessels. Lightning briefly lights the scene without damaging the chopper.

For lighting tests after starting either mode, press **1–6** for the six skies in sortie order. **5** selects night. **V** cycles through clear skies, rain, eastward wind, calm fog, westward rain and an eastward thunderstorm. Weather previews affect flight. **0** restores both lighting and weather defaults. These keys also work while paused. A new sortie or mission clears the preview.

## Timers and Hope

Fly high until **SCOUTING** appears in Arcade to pass over survivors without starting new timers. A rescue activates when you fly within 160 pixels horizontally of a survivor and at most 180 pixels above the water. Flares and sinking still start on sight. Up to two emergencies can be active at once (three from Sortie 7). Each group counts as one. Others wait until you’re in range with a free slot. Swimmers have **60 seconds**, raft occupants **120 seconds** and the burning boat crew **90 seconds**. Ferry passengers get **60 seconds** once the deck goes underwater.

The HUD shows the shortest running timer per group. Survivors wave faster at 30 seconds and a warning flashes above them in the last 10. Timers keep running offscreen and while passengers disembark. Catching someone stops their countdown. Anyone who falls out of the basket gets a fresh 60 seconds when they resurface. Falling out and drowning give nobody else extra time.

**Hope** triggers when a rider boards the chopper. Everyone with a running countdown within 160 horizontal pixels of the cabin gets 15 extra seconds, even across different rescues. Swimmers can stack Hope up to 90 seconds. A floating green number shows the time gained.
