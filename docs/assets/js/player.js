// Audio examples: one button per sound, one sound at a time.
(function () {
  var current = null;
  function stop(fig) {
    var a = fig.querySelector("audio");
    a.pause();
    fig.classList.remove("playing");
    var b = fig.querySelector(".play");
    b.setAttribute("aria-label", b.getAttribute("aria-label").replace(b.dataset.pause, b.dataset.play));
  }
  document.querySelectorAll("figure.sound").forEach(function (fig) {
    var a = fig.querySelector("audio");
    var b = fig.querySelector(".play");
    var bar = fig.querySelector(".bar i");
    b.addEventListener("click", function () {
      if (current && current !== fig) stop(current);
      if (a.paused) {
        a.play();
        fig.classList.add("playing");
        b.setAttribute("aria-label", b.getAttribute("aria-label").replace(b.dataset.play, b.dataset.pause));
        current = fig;
        if (window.posthog && window.posthog.capture) window.posthog.capture("sound_play", { sound: a.src.split("/").pop() });
      } else {
        stop(fig);
      }
    });
    a.addEventListener("timeupdate", function () {
      if (a.duration) bar.style.width = (100 * a.currentTime / a.duration) + "%";
    });
    a.addEventListener("ended", function () { stop(fig); bar.style.width = "0"; });
  });
})();
