# THE ROPE THAT STOPPED THE BRIDGE
Template: #216 — Split bamboo thunder (style code 40d)
Format: 9:16, 1080 × 1920, 24 fps, 45 seconds
Audio: None. Hinglish captions are burned into the picture, as requested.

## Original story
A suspended bamboo bridge is the only crossing into a mountain village. The bridge begins to swing violently while a loaded cart is stranded halfway across. Each jolt pushes the cart closer to the edge. Mira sees that the bridge's main problem is not the deck: one of its supporting ropes has gone slack. She spots the loose support line, jumps onto the span, winds it around a bamboo capstan and turns a long lever. The cable tightens, but the central bamboo support starts splitting beneath her. The split stops at a swollen node. The capstan holds the tension long enough for the cart to roll toward the far bank. Then the far anchor begins to crack. Mira drops the ratchet lock pin into place, securing the line and stopping the bridge's swing.

## Timed Hinglish captions
| Time | Caption |
|---|---|
| 0–5s | Ek rassi ne poore gaon ka pul girne se kaise bachaya? |
| 5–10s | Khaai ke upar bamboo bridge zor se jhul raha tha. |
| 10–15s | Beech mein loaded cart phans gaya. Har jhatke par woh fisal raha tha. |
| 15–20s | Mira ne loose support rope dekhi aur bridge par jump kiya. |
| 20–25s | Usne rope bamboo drum par lapeti, phir lever ghumaya. |
| 25–30s | Rassi tan gayi… lekin central bamboo beam uske neeche phatne laga. |
| 30–35s | Daraar mote node par ruk gayi. Drum ne tension pakad li. |
| 35–40s | Cart paar hua—tabhi far-side anchor crack hone laga. |
| 40–45s | Mira ne lock pin gira diya. Bridge ruk gaya. Gaon bach gaya. |

## Scene and motion plan
- Opening: wide portrait establishing shot of the suspended bamboo crossing, the gorge, the swaying deck and the stranded cart.
- Escalation: closer cart angle as the bridge oscillates and the cart slides back toward the middle.
- Character entrance: Mira jumps from the near-side bamboo onto the bridge toward the capstan.
- Mechanism reveal: show the loose support line, bamboo drum, rope coils and long lever.
- Signature #216 moment: the central bamboo support bends and splits; the split halts at a thick node.
- Payoff: the drum holds the cable; the cart moves to the far bank; the far anchor begins to split.
- Climax: the ratchet lock pin drops into place and the bridge stops swinging.
- Ending: a clear wide view of the saved crossing and village.

## Implementation notes
- New story, captions, bridge, capstan, cart, support lines, ratchet and camera timeline are authored for this film.
- The #216 source supplies its existing Mira/Dancer character, articulated rig and performance system, bamboo Reed model and split-node mechanics, materials and valley environment. The character rig and its built-in movement are reused and retimed; they are not claimed as a newly authored character animation.
- Export target: complete 45-second 1080x1920 H.264 at 24 fps, 1,080 frames, silent video, burned-in Hinglish captions.
- The GitHub Actions workflow must compile the C++ source, render the full timeline, burn captions, decode every frame, verify stream/format properties and upload a contact sheet plus source files.
