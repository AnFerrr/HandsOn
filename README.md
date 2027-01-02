# HandsOn

This project aims to fill for Linux, 
the spot the combo Joystick Gremlin, Vjoy and HIDHide fill on Windows.

HandsOn lets you create virtual joysticks on Linux, remap physical inputs to them, and hide physical devices from games/Steam.

It is currently very basic and loosely coded.

Features include:
- Creating virtual joysticks
- Setting the number of buttons/axes a virtual joystick has
- Binding an input from a physical joystick to that of a virtual one 
- Hiding/un-hiding physical joystick from games/Steam
- Saving and Loading configs

To be expected:
- Better README
- Better packaging/deployment
- Closable UI
- A way to launch from outside the terminal
- More configuration
- Input filters (soon)
- Scripting
- QOL

Pretty please, feel free to give me feedback. This is very rough and WILL be improved.
Whether it is code-wise or UI/UX-wise.

## Compilation
### Requirements
If going with the given commands requirements might be missing stuff at that exact minute:
- cmake version 3.16 minimum
- A c++ compiler with C++ 17
- Ninja (1.13.2)
- Conan with an existing conan profile (tested with 2.35.0)

If you know what you're doing, feel free to use your own compile chain.

### Obtaining source
```

git clone https://github.com/AnFerrr/HandsOn.git
cd HandsOn
```

### Configuring
```
git submodule update --recursive --remote
cd vendor/nativefiledialog-extended
git submodule update --init
cd ../../
conan install . --output-folder=build --build=missing -s build_type=Release
cmake -S . -G Ninja -B build -DCMAKE_BUILD_TYPE=Release
```

### Building
```
cmake --build build --config Release
```

## Usage
### Before Running
#### Hiding joysticks
To read joysticks, Steam and some games get access to device files from Linux.
Once they have that access, they cannot lose control of the files as long as they are running.
Thus, when hiding a joystick, Steam/games need to be restarted for changes to take effect.

Hiding a device doesn't work in /tmp. If you built the program in /tmp, move the executable outside of this directory.

#### Config files location
The saved config file (config.json) and imgui.ini currently need to stay in the current working directory at the time the program is ran.
For instance, if you launch it from a terminal from "/home/your_user", the aforementioned files need to be in that same path.

#### Why we need permissions
To hide joysticks from games and Steam, this program changes the permissions of device files.
Removing the read permissions from everyone, making Steam and games unable to read the joystick data.

#### How to give the program permissions
To do so, the program requires elevated permissions.
To avoid running the whole program as root/sudo, we give it the ability to get the capacity to change files
and during runtime, just while we need to change permissions, we give it the ability, and then take it away.

This command is what gives the program the ability to do so.
It doesn't need to be run every run. Only after copying, moving or compiling the executable.
```
sudo setcap cap_fowner=p ./build/hands_on
```

This command needs to be ran every time the executable is modified or moved.
So for instance every time you compile or cp the file somewhere else.

Future version will involve a cleaner deployment that will handle this for you.

### Actually running the software
For now there are no arguments, so it's as simple as running (or wherever you moved the executable):
```
./build/hands_on
```

Depending on your current working directory and the location of your binary, you may have to change the command with the relative or full path.
But this is basically it! Have fun!

### Actually using the software
Launch the software.

#### Creating a virtual joystick
Click the small "+" symbol in the tab bar where joystick are listed.
Congratulations! You created your first virtual joystick.
Click on its tab to add or remove virtual buttons and axes.

#### Binding inputs to virtual joysticks
Once your virtual joystick is ready, check your actual joystick is plugged in, if so it should appear to the left of the tabs.
Click the joystick you want to bind, a list of input categories should appear. Click on buttons or axes.
A list of inputs should appear. Click one. On the right, select a virtual joystick, an input you want to bind to.
There you go! The input should be redirected. If you know how to use it, you can use jstest to check your inputs are transmitted correctly.

#### Listening to inputs
To help you find which physical input corresponds to which input on screen.
The program has a handy "Listen to inputs" button, that will put the program in listening mode.
In this mode, the program will light up green the buttons and axes being interacted with.
For now it also opens them directly in the right part of the screen, ready for you to rebind.

#### Hiding joysticks
Finally, in your real joystick, click the "Hide joystick" button.
Read the prompt and confirm. Restart Steam and/or your game.
All set! :D your games should now see the virtual joysticks and their redirected input and not the original joystick! :D

Have fun!

#### Saving config
Before you close, you can press the "Save config" button on the top right to save your config for another time.

## Screenshots
![Alt text](/media/screenshot/binding.png?raw=true "Binding inputs")
![Alt text](/media/screenshot/listening_to_inputs.png?raw=true "Listening to inputs")

## Closing thoughts 
Thank you for taking the time to read this and checking out this little project of mine <3
I hope you can have some fun with this and that we can make this worthwhile :D

See you in space~
