// Tabler SVG icons. The MIT license is in tabler-icons-license.txt.
const animatedFigureIcons = {
    play: `<svg xmlns="http://www.w3.org/2000/svg" width="24" height="24" viewBox="0 0 24 24"
                 fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round"
                 stroke-linejoin="round" class="icon icon-tabler icons-tabler-outline icon-tabler-player-play"
                 aria-hidden="true">
        <path stroke="none" d="M0 0h24v24H0z" fill="none" />
        <path d="M7 4v16l13 -8l-13 -8" />
    </svg>`,
    pause: `<svg xmlns="http://www.w3.org/2000/svg" width="24" height="24" viewBox="0 0 24 24"
                  fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round"
                  stroke-linejoin="round" class="icon icon-tabler icons-tabler-outline icon-tabler-player-pause"
                  aria-hidden="true">
        <path stroke="none" d="M0 0h24v24H0z" fill="none" />
        <path d="M6 6a1 1 0 0 1 1 -1h2a1 1 0 0 1 1 1v12a1 1 0 0 1 -1 1h-2a1 1 0 0 1 -1 -1l0 -12" />
        <path d="M14 6a1 1 0 0 1 1 -1h2a1 1 0 0 1 1 1v12a1 1 0 0 1 -1 1h-2a1 1 0 0 1 -1 -1l0 -12" />
    </svg>`,
    previous: `<svg xmlns="http://www.w3.org/2000/svg" width="24" height="24" viewBox="0 0 24 24"
                     fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round"
                     stroke-linejoin="round" class="icon icon-tabler icons-tabler-outline icon-tabler-chevron-left"
                     aria-hidden="true">
        <path stroke="none" d="M0 0h24v24H0z" fill="none" />
        <path d="M15 6l-6 6l6 6" />
    </svg>`,
    next: `<svg xmlns="http://www.w3.org/2000/svg" width="24" height="24" viewBox="0 0 24 24"
                 fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round"
                 stroke-linejoin="round" class="icon icon-tabler icons-tabler-outline icon-tabler-chevron-right"
                 aria-hidden="true">
        <path stroke="none" d="M0 0h24v24H0z" fill="none" />
        <path d="M9 6l6 6l-6 6" />
    </svg>`,
    go: `<svg xmlns="http://www.w3.org/2000/svg" width="24" height="24" viewBox="0 0 24 24"
               fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round"
               stroke-linejoin="round" class="icon icon-tabler icons-tabler-outline icon-tabler-arrow-right"
               aria-hidden="true">
        <path stroke="none" d="M0 0h24v24H0z" fill="none" />
        <path d="M5 12l14 0" />
        <path d="M13 18l6 -6" />
        <path d="M13 6l6 6" />
    </svg>`,
};

async function mountAnimatedFigure(figure) {
    const poster = figure.querySelector(".animated-figure-poster");
    const frames = figure.querySelector(".animated-figure-frames");
    const loop = frames.hasAttribute("data-loop");
    const frameUrls = Array.from(frames.content.querySelectorAll("img"),
        (image) => new URL(image.getAttribute("src"), document.baseURI).href);
    const images = [poster.src, ...frameUrls];

    const playerBox = document.createElement("div");
    playerBox.className = "animated-figure-player";
    playerBox.innerHTML = `
        <canvas role="img" hidden></canvas>
        <fieldset class="animated-figure-controls" aria-label="Animation controls" disabled>
            <button type="button" class="animated-figure-toggle" aria-label="Play" title="Play">
                ${animatedFigureIcons.play}
            </button>
            <div class="animated-figure-timeline">
                <button type="button" class="animated-figure-previous"
                        aria-label="Previous frame" title="Previous frame" disabled>
                    ${animatedFigureIcons.previous}
                </button>
                <input type="range" min="1" value="1" aria-label="Timeline">
                <button type="button" class="animated-figure-next"
                        aria-label="Next frame" title="Next frame">
                    ${animatedFigureIcons.next}
                </button>
            </div>
            <form>
                <input type="number" min="1" value="1" aria-label="Frame number" required>
                <span class="animated-figure-frame-count"></span>
                <button type="submit" aria-label="Go to frame" title="Go to frame">
                    ${animatedFigureIcons.go}
                </button>
            </form>
        </fieldset>
        <p class="animated-figure-status" role="status">Loading frames…</p>`;
    frames.before(playerBox);

    const canvas = playerBox.querySelector("canvas");
    const controls = playerBox.querySelector("fieldset");
    const toggle = playerBox.querySelector(".animated-figure-toggle");
    const previous = playerBox.querySelector(".animated-figure-previous");
    const next = playerBox.querySelector(".animated-figure-next");
    const timeline = playerBox.querySelector('input[type="range"]');
    const frameNumber = playerBox.querySelector('input[type="number"]');
    const status = playerBox.querySelector(".animated-figure-status");

    timeline.max = frameNumber.max = images.length;
    playerBox.querySelector(".animated-figure-frame-count").textContent = `/ ${images.length}`;

    try {
        await poster.decode();
    } catch {
        status.textContent = "The first animation frame could not be loaded.";
        return;
    }

    canvas.width = poster.naturalWidth;
    canvas.height = poster.naturalHeight;
    canvas.setAttribute("aria-label", poster.alt || "Animation frame");
    playerBox.style.width = poster.style.width || `${poster.naturalWidth}px`;

    const player = new window.AnimateImages(canvas, {
        images,
        fps: Number(frames.dataset.fps),
        loop,
        preload: "all",
        fillMode: "contain",
        onPreloadFinished(instance) {
            if (instance.getTotalImages() !== images.length) {
                status.textContent = "Some animation frames could not be loaded.";
                return;
            }

            canvas.hidden = false;
            instance.updateCanvas();
            instance.setFrame(1);
            controls.disabled = false;
            status.hidden = true;
        },
        onAfterFrame(instance) {
            if (!canvas.hidden) {
                poster.hidden = true;
                // AnimateImages records the new index after the draw callback returns.
                queueMicrotask(() => updateTimeline(instance.getCurrentFrame()));
            }
        },
        onAnimationEnd() {
            updatePlaybackIcon(false);
        },
    });

    function updatePlaybackIcon(isPlaying) {
        const label = isPlaying ? "Pause" : "Play";
        toggle.innerHTML = isPlaying ? animatedFigureIcons.pause : animatedFigureIcons.play;
        toggle.setAttribute("aria-label", label);
        toggle.title = label;
    }

    function updateTimeline(frame) {
        timeline.value = frame;
        previous.disabled = frame === 1;
        next.disabled = frame === images.length;
        if (document.activeElement !== frameNumber) {
            frameNumber.value = frame;
        }
    }

    function seek(frame) {
        player.setFrame(frame);
        frameNumber.value = frame;
        updateTimeline(frame);
    }

    toggle.addEventListener("click", () => {
        if (player.isAnimating()) {
            player.stop();
            return;
        }
        if (!loop && player.getCurrentFrame() === images.length) {
            player.setFrame(1);
        }
        player.play();
        updatePlaybackIcon(true);
    });
    previous.addEventListener("click", () => seek(player.getCurrentFrame() - 1));
    next.addEventListener("click", () => seek(player.getCurrentFrame() + 1));
    timeline.addEventListener("input", () => seek(timeline.valueAsNumber));
    playerBox.querySelector("form").addEventListener("submit", (event) => {
        event.preventDefault();
        seek(frameNumber.valueAsNumber);
    });
}

document.addEventListener("DOMContentLoaded", () => {
    if (typeof window.AnimateImages !== "function") {
        return;
    }
    for (const figure of document.querySelectorAll(".animated-figure")) {
        if (figure.querySelector(".animated-figure-frames")) {
            mountAnimatedFigure(figure);
        }
    }
});
