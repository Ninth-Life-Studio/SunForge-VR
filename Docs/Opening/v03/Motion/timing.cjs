'use strict';

// All timings in frames on the 60 fps master.
const fps = 60, lead = 468, black = 90, gap = 18, tail = 30;
const extra = 30, card = 210 + extra;
const credits = 3 * card + 2 * gap + tail;
const duration = (lead + black + credits) / fps;
module.exports = {fps, lead, black, gap, extra, card, credits, duration};
