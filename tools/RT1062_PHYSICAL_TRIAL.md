# RT1062 physical classification bench validation

The competition camera source remains unchanged. `rt1062_physical_trial.py` is an instrumented bench copy of that source; it preserves the classifier, blob filters, target tracking, close threshold and command logic. UART is replaced by a recorder. It must not be installed as the competition camera program. Disconnect the drive power and keep the robot stationary. Run the bench script from the OpenMV IDE with the camera installed at the competition angle.

## Physical approach test

Set `EXPECTED_HEIGHT_MM` to the actual 50, 100 or 150 mm sign, `EXPECTED_VISIBLE_COLOR` to `R` or `G`, and give `TRIAL_ID` a unique identifier. Start with the sign out of view. Run the script, bring the real sign into view and move it towards the mounted camera along the normal approach path until the close line is reached. The script records the first decision or times out after 15 seconds; a timeout is counted as a failure. Copy the `PHYSICAL_TRIAL_CSV` result from the IDE terminal. Repeat with a new trial ID for the other signs, straight approaches and diagonal approaches. Record the angle, distance and lighting separately with the trial ID. Run the actual unmodified competition program again before driving. The tool tests the physical camera and its decision, not the complete moving vehicle.

## Evaluation

Count the number of correct first decisions divided by the total number of attempts, including no-command timeouts. Report a height confusion matrix with an UNKNOWN column and a separate passing-command accuracy. Do not discard failures. The historical ratios are approximately 2.05 and 2.92; the revised 2.485 boundary passes both reference values in software. A diagonal view can broaden the apparent width, lowering the ratio, so that the 150 mm class can overlap the 100 mm class. A fixed threshold cannot guarantee accuracy. A further threshold or geometry change requires real images from the mounted camera, rather than only the two historical ratios. This bench utility records real observations but does not generate any results without a physical trial.
