// The practice task's progress, independent of drawing and Windows input.
#pragma once

namespace rd {

class TourFlow {
public:
    enum class Step { PickUp, Space, Convert, Choose, Working, Success, Failed };
    enum class Result { Done, Failed, Cancelled };

    Step step = Step::PickUp;
    int job = 0;
    bool retry = false;

    void Reset() { step = Step::PickUp; job = 0; retry = false; }

    // The caller filters these signals to the practice file, never another open wheel.
    void Observe(bool dragging, bool practiceWheel, bool convert)
    {
        if (step == Step::Working || step == Step::Success || step == Step::Failed) return;
        if (practiceWheel) {
            step = convert ? Step::Choose : Step::Convert;
            retry = false;
        } else if (dragging) {
            step = Step::Space;
            retry = false;
        } else {
            if (step != Step::PickUp) retry = true;
            step = Step::PickUp;
        }
    }

    // Only called for DOCX made from the practice file. Repeated or unrelated jobs cannot complete it.
    bool Started(int id)
    {
        if (id <= 0 || step == Step::Working || step == Step::Success || step == Step::Failed) return false;
        job = id;
        step = Step::Working;
        return true;
    }

    bool Finished(int id, Result result)
    {
        if (step != Step::Working || id != job) return false;
        step = result == Result::Done ? Step::Success : Step::Failed;
        return true;
    }
};

}  // namespace rd
