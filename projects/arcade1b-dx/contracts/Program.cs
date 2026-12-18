using System.Text.Json;
using Arcade1B.Contracts;

Arcade1BAbi.ValidateLayout();

var rosterPath = Path.Combine(AppContext.BaseDirectory, "dx-roster.v1.json");
using var rosterDocument = JsonDocument.Parse(File.ReadAllText(rosterPath));
var fighters = rosterDocument.RootElement.GetProperty("fighters");
if (fighters.ValueKind != JsonValueKind.Array || fighters.GetArrayLength() != 16)
    throw new InvalidOperationException("DX roster must contain exactly CH-01 through CH-16.");

var ids = new HashSet<string>(StringComparer.Ordinal);
var names = new HashSet<string>(StringComparer.Ordinal);
foreach (var fighter in fighters.EnumerateArray())
{
    var id = fighter.GetProperty("id").GetString();
    var name = fighter.GetProperty("name").GetString();
    if (string.IsNullOrWhiteSpace(id) || string.IsNullOrWhiteSpace(name) ||
        !ids.Add(id) || !names.Add(name))
        throw new InvalidOperationException("DX roster identifiers and names must be unique.");
    if (fighter.GetProperty("hp").GetInt32() <= 0 ||
        fighter.GetProperty("punch").GetInt32() <= 0 ||
        fighter.GetProperty("kick").GetInt32() <= 0 ||
        fighter.GetProperty("speed").GetInt32() is < 1 or > 10 ||
        string.IsNullOrWhiteSpace(fighter.GetProperty("signature").GetString()))
        throw new InvalidOperationException($"Invalid combat data for {id}.");
}

var expectedIds = Enumerable.Range(1, 16).Select(i => $"CH-{i:00}").ToHashSet();
if (!ids.SetEquals(expectedIds))
    throw new InvalidOperationException("The DX roster IDs must be contiguous CH-01..CH-16.");

var report = new RunReport(
    Author: "Ivan-VHS",
    TaskId: "DAK-ARCADE1B-DX-ABI",
    Status: "ABI_AND_ROSTER_PASS",
    FinalStateCrc32: 0U,
    FinalStateXxHash64: 0UL,
    FinalTick: 0UL);

if (string.IsNullOrWhiteSpace(report.Author) ||
    string.IsNullOrWhiteSpace(report.TaskId))
    throw new InvalidOperationException("RunReport author and task identity are required.");

Console.WriteLine("ARCADE1B_DX_DOTNET9_ABI:PASS");
Console.WriteLine("ARCADE1B_DX_ROSTER_16:PASS");
RunReportWriter.WriteAtomic(Path.Combine(AppContext.BaseDirectory, "arcade1b-run-report.json"), report);
