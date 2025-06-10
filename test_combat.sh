#!/bin/bash

echo "Testing combat system..."

# Send sequence: select 1v1 mode, character 0, then attack (1), select attack card (3), stop attack (0)
(
    echo "1"      # 1v1 mode
    sleep 0.5
    echo "0"      # character 0 (Little Red Riding Hood)
    sleep 0.5
    echo "1"      # attack action
    sleep 0.5
    echo "3"      # select card 3 (should be an attack card)
    sleep 0.5
    echo "0"      # stop attack sequence
    sleep 1
    echo "q"      # quit
) | timeout 5s ./tui_test

echo -e "\n\nChecking engine log for combat results:"
tail -15 engine.log