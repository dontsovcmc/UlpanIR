# UlpanIR

[<img src="docs/img/flags/en.svg" width="24" height="18" alt=""> English](README.md) ·
[<img src="docs/img/flags/ru.svg" width="24" height="18" alt=""> Русский](README.ru.md) ·
[<img src="docs/img/flags/he.svg" width="24" height="18" alt=""> עברית](README.he.md)

A small two-button remote on a key ring, made for teachers in the classroom. Press a button — the projector turns
on or off. You choose what each button does, from your computer, in a couple of minutes.

## What it can do

- **Projector and TV.** On/off, blank screen, freeze frame, volume, mute, switch input. Codes for Optoma projectors
  and Panasonic TVs are ready to choose from a list.
- **Don't know the projector model?** Press “I don't know the model”: the page tries the codes one by one and asks
  if it worked. You answer “Yes” or “No”.
- **Laptop and phone (Bluetooth).** Turn slides, take a photo with the phone camera, record video on an iPhone.
- **Battery.** One CR2032 coin cell. Between presses the remote is fully off and uses no power.

## How to set it up

1. Hold both buttons on the remote for 4 seconds, until the light starts blinking.
2. Open **https://dontsovcmc.github.io/UlpanIR/** in Chrome or Edge — on a computer with Bluetooth or on an
   Android phone.
3. Press “Connect” and choose “UlpanIR” in the list.
4. Choose what each button does. Everything is saved to the remote right away; “Test” sends the code at once.
5. Done — press “Disconnect”.

<img src="docs/img/readme-en-1.png" width="320" alt="Connecting the remote"> <img src="docs/img/readme-en-2.png" width="320" alt="Choosing the code for a button">

## The light on the remote

- **On while you press** — the remote is sending the code.
- **Blinks twice** — this button has no code yet: set it up on the page.
- **Keeps blinking** — setup mode. If nothing happens for a minute, the remote turns off.
- **Fades out slowly after a press** — the battery is low, time to replace the CR2032.

For developers: [development.md](development.md) (in Russian).

## License

[MIT](LICENSE). Thanks to [Flipper-IRDB](https://github.com/Lucaslhm/Flipper-IRDB) (CC0) for help with the button
codes.
