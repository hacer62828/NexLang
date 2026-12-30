# NexLang language support for Visual Studio Code

This folder contains a syntax-only VS Code extension for NexLang `.nexl` files.

## Features

- NexLang command and control-word highlighting.
- Text literal highlighting using NexLang's `##...##` delimiters.
- Quoted names, numbers, operators, and `!!` line comments.
- Bracket matching and automatic closing pairs.

## Install locally

1. Open `editors/vscode-nexlang` as a folder in Visual Studio Code.
2. Press `F5` to launch an Extension Development Host.
3. Open an existing `.nexl` file in the new window.

This is an editor grammar, not a compiler. It does not execute programs or change GitHub.com's own file viewer.

## GitHub.com highlighting

GitHub.com uses GitHub Linguist and its centrally maintained language/grammar catalog. A grammar stored in this repository is not automatically loaded by github.com. Native GitHub highlighting requires NexLang support to be accepted into Linguist. Linguist's documented process also requires evidence that an extension is used across a sufficient number of repositories, so this repository prepares the grammar but does not claim that GitHub has accepted NexLang.
