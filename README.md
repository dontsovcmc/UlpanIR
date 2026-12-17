# UlpanIR — your own projector remote. On your keys.

[<img src="docs/img/flags/en.svg" width="24" height="18" alt=""> English](README.md) ·
[<img src="docs/img/flags/ru.svg" width="24" height="18" alt=""> Русский](README.ru.md) ·
[<img src="docs/img/flags/he.svg" width="24" height="18" alt=""> עברית](README.he.md)

<img src="docs/img/readme-hero.jpg" width="100%" alt="UlpanIR on your keys, the projector in the classroom">

<img src="docs/img/readme-remote.jpg" align="right" width="240" alt="UlpanIR on a key ring with a CR2032 battery">

A small two-button remote on a key ring, made for teachers in the classroom. It lives in the case of a $1 Bluetooth
selfie button: the same case and buttons, new electronics inside. You choose what each button does, from your
computer, in a couple of minutes.

The remote has two modes; you switch between them on the setup page.

## Mode 1. IR remote: projector and TV

- On/off, blank screen, freeze frame, volume, mute, switch input — pick any two for the two buttons.
- Codes for Optoma projectors and Panasonic TVs are ready to choose from a list.
- **Don't know the projector model?** Press “I don't know the model”: the page tries the codes one by one and asks
  if it worked. You answer “Yes” or “No”.

## Mode 2. Bluetooth: laptop and phone

- **Slides:** next and previous slide, page up and down, Enter — the remote works like a presentation clicker.
- **Phone:** take a photo with the phone camera, or record video on an iPhone while you hold the button.
- Pair it once in the Bluetooth settings of the laptop or phone, the page shows the steps. After that, a press of a
  button connects it by itself.

<img src="docs/img/readme-en-ir.png" width="320" alt="IR mode: the code for a button"> <img src="docs/img/readme-en-ble.png" width="320" alt="Bluetooth mode: slides">

## How to set it up

1. Hold both buttons on the remote for 4 seconds, until the light starts blinking.
2. Open **https://dontsovcmc.github.io/UlpanIR/** in Chrome or Edge — on a computer with Bluetooth or on an
   Android phone.
3. Press “Connect” and choose “UlpanIR” in the list.
4. Choose the mode and what each button does. Everything is saved to the remote right away; “Test” sends the code
   at once.
5. Done — press “Disconnect”.

<img src="docs/img/readme-en-connect.png" width="320" alt="Connecting the remote">

## The light on the remote

- **On while you press** — the remote is sending the code.
- **Blinks twice** — this button has no code yet: set it up on the page.
- **Keeps blinking** — setup mode. If nothing happens for a minute, the remote turns off.
- **Fades out slowly after a press** — the battery is low, time to replace the CR2032.

The battery is one CR2032 coin cell. Between presses the remote is fully off and uses no power.

For developers: [development.md](development.md) (in Russian).

## License

[MIT](LICENSE). Thanks to [Flipper-IRDB](https://github.com/Lucaslhm/Flipper-IRDB) (CC0) for help with the button
codes.
