## Documentation
Here the main state functions will be explained: <br>

1. Update function: This will be called continuously. Think of it as the main loop
2. Enter / Exit function: These will be called when entering or exiting a state. These are so we can set preferred next states (e.g. orbit to ball -> hide ball)
3. Guard function: This is used to prevent one state from switching to another (e.g. hide ball -> go straight for goal)