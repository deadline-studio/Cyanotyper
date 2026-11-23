<div align="center">
  <img src="../../Resources/plugin_logo.png" alt="Cyanotyper Logo" width="500" />
</div>

> [!NOTE]
> This README file is translated by AI.

# Cyanotyper

Cyanotyper is an Unreal Engine plugin that converts Blueprints into a custom text-based format called **Cyanotype**.

Cyanotype provides a highly readable representation of Blueprints, making it easy to track and compare changes using version control systems. It also allows you to inspect Blueprint contents without launching Unreal Engine.

Changes to Blueprints are automatically reflected in their corresponding Cyanotype files, ensuring they stay up to date without any manual conversion.

> [!NOTE]
> This plugin has been tested with Unreal Engine 5.8.

# Table of Contents
- [Installation Guide](#installation-guide)
  - [Building from Source](#building-from-source)
- [Usage](#usage)

# Installation Guide

> [!IMPORTANT]
> The following installation instructions are intended for Windows environments.

## Building from Source

1. Navigate to your project's `Plugins/` directory.
2. Run the following command:

   ```bash
   git clone --branch main --single-branch --depth 1 https://github.com/deadline-studio/Cyanotyper.git
   ```

3. Launch your project and compile the plugin.
4. Restart the Unreal Editor after compilation.

# Usage

Cyanotyper automatically converts all Blueprints into Cyanotype files and stores them in the `ProjectRoot/Cyanotypes/` directory.

When the editor starts, Cyanotyper scans for Blueprint changes and creates or updates the corresponding Cyanotype files. After the initial scan, files are automatically synchronized whenever a Blueprint is saved.

No additional configuration or manual steps are required. Simply add the `ProjectRoot/Cyanotypes/` directory to your version control system.