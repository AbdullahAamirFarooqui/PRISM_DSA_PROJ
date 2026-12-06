// UndoManager.h
// Undo and redo with two stacks. Before a cleaning step the whole dataset is
// saved on the undo stack, so a step can be taken back by copying it back.
#pragma once
#include "Dataset.h"
#include "../DSA/Stack.h"

class UndoManager {
    Stack<Dataset> undoStack;
    Stack<Dataset> redoStack;

public:
    // Saves the state before a change. A new change makes the old redo list useless.
    void saveState(const Dataset& data) {
        undoStack.push(data);
        redoStack.clear();
    }

    bool canUndo() const { return !undoStack.isEmpty(); }
    bool canRedo() const { return !redoStack.isEmpty(); }
    int getUndoDepth() const { return undoStack.getSize(); }
    int getRedoDepth() const { return redoStack.getSize(); }

    // Goes back to the state before the last change.
    bool undo(Dataset& data) {
        if (!canUndo()) return false;
        redoStack.push(data);
        data = undoStack.pop();
        return true;
    }

    // Applies the change that was taken back last.
    bool redo(Dataset& data) {
        if (!canRedo()) return false;
        undoStack.push(data);
        data = redoStack.pop();
        return true;
    }

    void clear() {
        undoStack.clear();
        redoStack.clear();
    }
};
