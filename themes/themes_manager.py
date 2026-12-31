# themes_manager.py
# Authors:
#   - Maxime "M4x1m3" FRIESS
#   - Quentin Guidee

import sys
import argparse
import os
import json
import shutil
import subprocess


def check_for_git():
    try:
        output = subprocess.check_output(["git", "--version"])
        return True
    except FileNotFoundError:
        print("ERROR: Git not found! Can't download theme from the internet.", file=sys.stderr)
        return False


def check_git_remote(remote_url):
    try:
        output = subprocess.check_output(["git", "ls-remote", remote_url], env=dict(os.environ, GIT_ASKPASS="/bin/true"), stderr=subprocess.PIPE)
        return True
    except subprocess.CalledProcessError:
        print("ERROR: Invalid remote " + remote_url + "!", file=os.stderr)
        return False


def git_pull(folder):
    try:
        print("Updating " + folder + "...", file=sys.stderr)
        output = subprocess.check_output(["git", "-C", folder, "pull"], env=dict(os.environ, GIT_ASKPASS="/bin/true"), stderr=subprocess.PIPE)
        return True
    except subprocess.CalledProcessError:
        return False


def git_clone(url, folder):
    try:
        print("Cloning " + url + " into " + folder + "...", file=sys.stderr)
        output = subprocess.check_output(["git", "clone", url, folder, "--recurse-submodules"], env=dict(os.environ, GIT_ASKPASS="/bin/true"), stderr=subprocess.PIPE)
        return True
    except subprocess.CalledProcessError:
        return False


def get_icons_list():
    """
    Load icon list from file
    """
    with open(os.path.dirname(os.path.realpath(__file__)) + os.path.sep + "icons.json", "r") as json_file:
        data = json.load(json_file)

    return data


def get_data(theme, path):
    """
    Load theme from file
    """
    try:
        with open(path + os.path.sep + theme + ".json", "r") as json_file:
            data = json.load(json_file)
    except FileNotFoundError:
        print("ERROR: Theme " + theme + " doesn't exist!", file=sys.stderr)
        sys.exit(3)

    return data


# Colors that aren't in the themes: (light, dark)
DEFAULT_COLORS = {
    "YellowDark": ("ffb734", "ffb734"),
    "YellowLight": ("ffcc7b", "ffcc7b"),
    "PurpleBright": ("d0d0e0", "d0d0e0"),
    "PurpleDark": ("414147", "414147"),
    "GrayWhite": ("f5f5f5", "080808"),
    "GrayBright": ("ececec", "202020"),
    "GrayMiddle": ("d9d9d9", "282828"),
    "GrayDark": ("a7a7a7", "7a7a7a"),
    "GrayVeryDark": ("8c8c8c", "8c8c8c"),
    "Select": ("d4d7e0", "2b3350"),
    "SelectDark": ("b0b8d8", "3a4570"),
    "WallScreen": ("f7f9fa", "080808"),
    "WallScreenDark": ("e0e6ed", "191f26"),
    "SubTab": ("b8bbc5", "3a3d47"),
    "LowBattery": ("f30211", "f30211"),
    "Red": ("ff000c", "ff000c"),
    "RedLight": ("fe6363", "fe6363"),
    "Magenta": ("ff0588", "ff0588"),
    "Turquoise": ("60c1ec", "60c1ec"),
    "Pink": ("ffabb6", "ffabb6"),
    "Blue": ("5075f2", "5075f2"),
    "BlueLight": ("718fee", "718fee"),
    "Orange": ("fe871f", "fe871f"),
    "Green": ("50c102", "50c102"),
    "GreenLight": ("52db8f", "52db8f"),
    "Brown": ("8d7350", "8d7350"),
    "Purple": ("6e2d79", "6e2d79"),
    "BlueishGrey": ("919ea4", "919ea4"),
    "PopUpBackground": ("000000", "282828"),
    # Python
    "CodeAutocomplete": ("c6c6c6", "5a5a5a"),
    # Laboratory
    "LabInk": ("303030", "d8d8d8"),
    "LabGray": ("909090", "808080"),
    "LabLightGray": ("d0d0d0", "404040"),
    "LabPaper": ("ffffff", "000000"),
    "LabRed": ("d03030", "f05858"),
    "LabBlue": ("2860d0", "5c92ff"),
    "LabGreen": ("189048", "38c070"),
    "LabPurple": ("9030b0", "c878e8"),
}


def flatten_colors(data):
    """
    Return the colors of a theme, by name in the palette
    """
    colors = {}
    for key, value in data["colors"].items():
        if type(value) is str:
            colors[key] = value.lower()
        else:
            for sub_key in value:
                colors[key + sub_key] = value[sub_key].lower()
    return colors


def get_dark_data(theme, path):
    """
    Load the theme used by the dark mode: omega_dark for omega_light
    """
    if theme.endswith("_light") and os.path.isfile(path + os.path.sep + theme[:-len("light")] + "dark.json"):
        return get_data(theme[:-len("light")] + "dark", path)
    return get_data(theme, path)


def write_palette_h(data, dark_data, file_p):
    """
    Write the header to file_p
    """
    light = flatten_colors(data)
    dark = flatten_colors(dark_data)
    colors = {name: (light[name], dark.get(name, light[name])) for name in light}
    for name in DEFAULT_COLORS:
        colors.setdefault(name, DEFAULT_COLORS[name])
    # The other colors change with Palette::setDark
    constants = [name for name in colors if colors[name][0] == colors[name][1]]
    variables = [name for name in colors if name not in constants]

    file_p.write("#ifndef ESCHER_PALETTE_H\n")
    file_p.write("#define ESCHER_PALETTE_H\n\n")
    file_p.write("#include <kandinsky/color.h>\n")
    file_p.write("#include <stddef.h>\n\n")

    file_p.write("// name\n#define PALETTE_CONSTANT_COLORS(X)")
    for name in constants:
        file_p.write(" \\\n  X(" + name + ")")
    file_p.write("\n\n// name, light, dark\n#define PALETTE_THEME_COLORS(X)")
    for name in variables:
        file_p.write(" \\\n  X(" + name + ", 0x" + colors[name][0] + ", 0x" + colors[name][1] + ")")
    file_p.write("\n\n")

    file_p.write("class Palette {\n")
    file_p.write("public:\n")
    file_p.write("  /* The views keep their colors: the ones that already exist have to be created\n")
    file_p.write("   * again after this, see AppsContainer::setDarkMode. */\n")
    file_p.write("  static void setDark(bool dark);\n")
    file_p.write("  static bool isDark() { return s_isDark; }\n\n")
    for name in constants:
        file_p.write("  constexpr static KDColor " + name + " = KDColor::RGB24(0x" + colors[name][0] + ");\n")
    file_p.write("  constexpr static KDColor Cyan = KDColorBlue;\n")
    for name in variables:
        file_p.write("  static KDColor " + name + ";\n")

    file_p.write("\n  constexpr static KDColor DataColor[] = {Red, Blue, Green, YellowDark, Magenta, Turquoise, Pink, Orange};\n")
    file_p.write("  constexpr static KDColor DataColorLight[] = {RedLight, BlueLight, GreenLight, YellowLight};\n")
    file_p.write("  static KDColor AtomColor[11];\n\n")

    file_p.write("  constexpr static size_t numberOfDataColors() { return sizeof(DataColor)/sizeof(KDColor); }\n")
    file_p.write("  constexpr static size_t numberOfLightDataColors() { return sizeof(DataColorLight)/sizeof(KDColor); }\n")
    file_p.write("  static KDColor nextDataColor(int * colorIndex);\n")
    file_p.write("private:\n")
    file_p.write("  static bool s_isDark;\n")
    file_p.write("};\n\n")

    file_p.write("#endif\n")


def handle_git(args):
    output_folder = os.path.basename(args.repo)
    output_folder = output_folder[:-4] if output_folder.endswith(".git") else output_folder  # Remove .git extension if present.

    output_path = os.path.dirname(os.path.realpath(__file__)) + os.path.sep + "themes" + os.path.sep + "git" + os.path.sep + output_folder

    if (not args.icon):  # Assume .h is called before icons, avoiding lot of pull for nothing.
        if (os.path.exists(output_path)):  # If directory exists, try to pull
            if (not git_pull(output_path)):  # If can't pull, delete and re-clone.
                shutil.rmtree(output_path)
                git_clone(args.repo, output_path)
        else:  # If directory doesn't exist, clone.
            git_clone(args.repo, output_path)

    handle_theme(args, output_path)


def handle_theme(args, path):
    data = get_data(args.theme, path)

    if (args.icon):
        # Get the icon in the icon theme folder
        icons = get_icons_list()

        icon_path = path + os.path.sep + data["icons"] + os.path.sep + icons[args.output.replace(args.build_dir, "")]

        # Check if the file exists
        if os.path.isfile(icon_path):
            # If yes, copy from theme
            shutil.copyfile(icon_path, args.output)
        else:
            # If no, copy from src
            print(" (!!)   Icon " + icons[args.output.replace(args.build_dir, "")] + " not found in icon theme " + data["icons"] + ". Using default!")
            shutil.copyfile(args.output.replace(args.build_dir, ""), args.output)
    else:
        if (args.stdout):
            write_palette_h(data, get_dark_data(args.theme, path), sys.stdout)
        else:
            with open(args.output, "w") as palette_file:
                write_palette_h(data, get_dark_data(args.theme, path), palette_file)


def main(args):
    if (args.list):
        print(" ==== Local themes ====")
        for file_info in os.listdir(os.path.dirname(os.path.realpath(__file__)) + os.path.sep + "themes" + os.path.sep + "local"):
            if (file_info.endswith(".json")):
                filename = os.path.splitext(file_info)[0]
                print(filename)
        sys.exit(0)
    else:
        if (args.theme == None or args.repo == None):
            print("Please specify repo and theme or use --list!", file=sys.stderr)
            sys.exit(2)

    if args.repo == "local":
        handle_theme(args, os.path.dirname(os.path.realpath(__file__)) + os.path.sep + "themes" + os.path.sep + "local")
    else:
        if check_for_git():
            if (check_git_remote(args.repo)):
                handle_git(args)
            else:
                sys.exit(5)
        else:
            sys.exit(6)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description="Process the themes.")
    parser.add_argument("repo", nargs="?", help="git remote from wtich to get the themes from. Set to \"local\" for included themes")
    parser.add_argument("theme", nargs="?", help="the name of the theme")
    parser.add_argument("output", nargs="?", help="path to the output header file")
    parser.add_argument("build_dir", nargs="?", help="path to the output folder")
    parser.add_argument("-l", "--list", help="list locals themes", action="store_true")
    parser.add_argument("-i", "--icon", help="outputs an icon instead of a header", action="store_true")
    parser.add_argument("--stdout", help="print palette.h to stdout", action="store_true")

    args = parser.parse_args()
    main(args)
