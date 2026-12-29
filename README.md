# HandsOn

This project aims to fill for Linux, 
the spot the combo Joystick Gremlin, Vjoy and HIDHide fill on Windows.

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
If going with the given commands requires(Might be missing stuff at that exact minute. I need to cleanup my build process):
- cmake version 3.16 minimum
- A c++ compiler with C++ 17
- Ninja (1.13.2)
- Conan (tested with 2.35.0)

If you know what you're doing, feel free to use your own compile chain.

### Obtaining source
```
git clone https://github.com/AnFerrr/HandsOn.git
cd HandsOn
```

### Configuring
```
conan install . --output-folder=build --build=missing -s build_type=Release
cmake -S . -G Ninja -B build -DCMAKE_BUILD_TYPE=Release
```

### Building
```
cmake --build build --config Release
```

### Running

To hide joysticks from games and Steam, this program changes the permissions of device files.
Removing the read permissions from everyone, making Steam and games unable to read the joystick data.

To do so, the program requires elevated permissions.
To avoid running the whole program as root/sudo, we give it the ability to get elevated
and during runtime, just while we need to change permissions, we give it the ability, and then take it away.

This command is what gives the program the ability to do so.
```
sudo setcap cap_fowner=p ./build/hands_on
```

This command needs to be ran every time the executable is modified or moved.
So for instance every time you compile or cp the file somewhere else.

Future version will involve a cleaner deployment that will handle this for you.

## Important
### Hiding joysticks
To read joysticks, Steam and some games get access to device files from Linux.
Once they have that access, they cannot lose control of the files as long as they are running.
Thus, when hiding a joystick, Steam/games need to be restarted for changes to take effect.

### Running and moving the executable
The saved config file and imgui.ini currently need to stay in the current working directory at the time the program is ran.
For instance, if you launch it from a terminal from "/home/your_user", the aforementioned files need to be in that same path.

### Some screenshots
![Alt text](/media/screenshot/binding.png?raw=true "Binding inputs")
![Alt text](/media/screenshot/listening_to_inputs.png?raw=true "Listening to inputs")

## Closing thoughts 
Thank you for taking the time to read this and checking out this little project of mine <3
I hope you can have some fun with this and that we can make this worthwhile :D

See you in space~
