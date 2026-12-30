const button = document.querySelector("#check");
const result = document.querySelector("#result");

button?.addEventListener("click", async () => {
  result.textContent = "Requesting…";
  try {
    const response = await fetch("/api/health", { headers: { Accept: "application/json" } });
    if (!response.ok) throw new Error("HTTP " + response.status);
    result.textContent = JSON.stringify(await response.json(), null, 2);
  } catch (error) {
    result.textContent = String(error);
  }
});
