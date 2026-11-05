// Guard the tour against false completion, unrelated results and abandoned drags.
#include "../src/tour_flow.h"
#include <cassert>
#include <cstdio>

int main()
{
    using Flow = rd::TourFlow;
    using Step = Flow::Step;
    Flow tour;
    tour.Observe(false, false, true);   // an unrelated Convert wheel must not count
    assert(tour.step == Step::PickUp);
    tour.Observe(true, false, false);
    assert(tour.step == Step::Space);
    tour.Observe(false, false, false);  // let go before opening the wheel
    assert(tour.step == Step::PickUp && tour.retry);
    tour.Observe(true, false, false);
    tour.Observe(true, true, false);
    assert(tour.step == Step::Convert);
    tour.Observe(false, true, false);   // early drop: recover by clicking, no restart
    assert(tour.step == Step::Convert);
    tour.Observe(false, true, true);
    assert(tour.step == Step::Choose);
    tour.Observe(false, true, false);   // switching back must restore the Convert instruction
    assert(tour.step == Step::Convert);
    tour.Observe(false, false, false);  // Escape closes the wheel
    assert(tour.step == Step::PickUp && tour.retry);

    tour.Observe(true, true, true);     // Lite starts directly on Convert
    assert(tour.step == Step::Choose);
    assert(!tour.Finished(12, Flow::Result::Done)); // any earlier job is irrelevant
    assert(tour.Started(12));
    assert(!tour.Started(13));
    tour.Observe(false, false, false);  // closing the wheel doesn't cancel a running job
    assert(tour.step == Step::Working);
    assert(!tour.Finished(13, Flow::Result::Done));
    assert(tour.step == Step::Working);
    assert(tour.Finished(12, Flow::Result::Done));
    assert(tour.step == Step::Success);
    assert(!tour.Finished(12, Flow::Result::Failed)); // duplicate/late notifications
    assert(!tour.Started(14));

    tour.Reset();
    assert(tour.Started(20));
    assert(tour.Finished(20, Flow::Result::Cancelled));
    assert(tour.step == Step::Failed);
    tour.Observe(true, true, true);
    assert(tour.step == Step::Failed); // keep recovery visible until the user retries
    tour.Reset();
    assert(!tour.Finished(20, Flow::Result::Done)); // late result from before Retry
    assert(tour.Started(21));
    assert(tour.Finished(21, Flow::Result::Failed));
    assert(tour.step == Step::Failed);
    std::puts("Tour flow: hands-on progress, early release, retries and job isolation passed.");
}
