namespace Dak.ResourceOrchestrator;

public static class LadderChoicePreprocessor
{
    public static IReadOnlyList<ChoiceCandidate> Prepare(
        IEnumerable<ChoiceCandidate> candidates,
        ResourceBudget budget)
    {
        ArgumentNullException.ThrowIfNull(candidates);
        ArgumentNullException.ThrowIfNull(budget);
        budget.Validate();

        var materialized = candidates.ToArray();
        if (materialized.Any(candidate => candidate is null ||
            string.IsNullOrWhiteSpace(candidate.Id) || candidate.CpuUnits == 0 || candidate.MemoryBytes <= 0 ||
            !Enum.IsDefined(candidate.Priority) || candidate.Sequence <= 0))
        {
            throw new ArgumentException("Every choice needs an ID and positive resource estimates.", nameof(candidates));
        }

        return materialized
            .Where(candidate => candidate.CpuUnits <= budget.CpuUnits && candidate.MemoryBytes <= budget.MemoryBytes)
            .OrderByDescending(candidate => candidate.Priority)
            .ThenBy(candidate => candidate.DeadlineUtc ?? DateTimeOffset.MaxValue)
            .ThenBy(candidate => candidate.MemoryBytes)
            .ThenBy(candidate => candidate.CpuUnits)
            .ThenBy(candidate => candidate.Sequence)
            .ThenBy(candidate => candidate.Id, StringComparer.Ordinal)
            .ToArray();
    }
}

public static class TaskConcretizer
{
    public static ConcreteTask Concretize(TaskRequest request)
    {
        ArgumentNullException.ThrowIfNull(request);
        RequireText(request.Id, nameof(request.Id));
        RequireText(request.Goal, nameof(request.Goal));
        RequireText(request.Target, nameof(request.Target));
        RequireText(request.AcceptanceCriterion, nameof(request.AcceptanceCriterion));

        if (request.EstimatedCpuUnits == 0 || request.EstimatedMemoryBytes <= 0)
        {
            throw new ArgumentOutOfRangeException(nameof(request), "Task resource estimates must be positive.");
        }

        return new ConcreteTask(
            request.Id.Trim(),
            request.Goal.Trim(),
            request.Target.Trim(),
            request.AcceptanceCriterion.Trim(),
            request.Priority,
            request.EstimatedCpuUnits,
            request.EstimatedMemoryBytes,
            request.DeadlineUtc,
            new[] { "prepare", "execute", "verify" });
    }

    private static void RequireText(string value, string fieldName)
    {
        if (string.IsNullOrWhiteSpace(value) || value.Length > 512)
        {
            throw new ArgumentException("Task fields must contain 1..512 non-whitespace characters.", fieldName);
        }
    }
}

public static class MoveUnifier
{
    public static IReadOnlyList<OperationIntent> Unify(IEnumerable<OperationIntent> intents)
    {
        ArgumentNullException.ThrowIfNull(intents);
        var unique = new Dictionary<string, OperationIntent>(StringComparer.Ordinal);
        foreach (var intent in intents)
        {
            if (intent is null || string.IsNullOrWhiteSpace(intent.TaskId) ||
                string.IsNullOrWhiteSpace(intent.Target) || string.IsNullOrWhiteSpace(intent.IdempotencyKey) ||
                !Enum.IsDefined(intent.Kind) || !Enum.IsDefined(intent.Priority)[[Ù\]Y[ÙHH
BÂÝÈ]È\Ý[Y[^Ù\[ÛÜ\][Û[[È\]Z\HH\ÚË\Ù]Y[\Ý[ÞHÙ^H[ÛÝÛÜ\][Û[Y[Ù[[ÊJNÂB\Ù^HH[[Y[\Ý[ÞRÙ^K[J
NÂY
[\]YKQÙ][YJÙ^KÝ]\^\Ý[ÊJBÂY
^\Ý[Ë\ÚÒYOH[[\ÚÒY^\Ý[ËÚ[OH[[Ú[^\Ý[Ë\Ù]OH[[\Ù]
BÂÝÈ]È[[YÜ\][Û^Ù\[Û[Y[\Ý[ÞHÙ^HØ\È]\ÙYÜHY\[Ü\][ÛNÂBÛÛ[YNÂB[\]YKY
Ù^K[[Ú]ÈY[\Ý[ÞRÙ^HHÙ^HJNÂB]\[\]YK[Y\ÂÜ\Q\ØÙ[[Ê[[O[[[Ü]JB[J[[O[[XY[U]ÈÏÈ]U[YSÙÙ]X^[YJB[J[[O[[Ù\]Y[ÙJB[J[[O[[Y[\Ý[ÞRÙ^KÝ[ÐÛÛ\\\Ü[[
BÐ\^J
NÂBBXXÈÝ]XÈÛ\ÜÈ[[ÙYÛÜÐ[[Ù\ÂXXÈÝ]XÈÛÜÙ\ØYÚÛÜÙJQ[[Y\XOÛÜÙ\ØYÛÜÙ\ÊBÂ\Ý[Y[[^Ù\[ÛÝÒY[
ÛÜÙ\ÊNÂ\X]\X[^YHÛÜÙ\ËÐ\^J
NÂY
X]\X[^Y[ÝOH
BÂÝÈ]È\Ý[Y[^Ù\[Û]X\ÝÛHÛÜÙ\\È\]Z\Y[Y[ÙÛÜÙ\ÊJNÂBY
X]\X[^Y[JÛÜÙ\OÛÜÙ\\È[Ý[Ë\Ó[ÜÚ]TÜXÙJÛÜÙ\ÛÜÙ\Y
JJBÂÝÈ]È\Ý[Y[^Ù\[Û]\HÛÜÙ\\]Z\\ÈHÝXHQ[Y[ÙÛÜÙ\ÊJNÂB]\X]\X[^YÙ[XÝ
ÛÜÙ\O]ÈÈÛÜÙ\HÛÜÙ\ØÛÜHH]]T\ÛÝ\ÙTÛXÞKÛÜÙ\ØY
ÛÜÙ\HJBÜ\J][HO][KØÛÜJB[J][HO][KÛÜÙ\XÝ]U\ÚÜÊB[J][HO][KÛÜÙ\ÛÜÙ\YÝ[ÐÛÛ\\\Ü[[
B\Ý

BÛÜÙ\ÂBB