namespace Dak.ResourceOrchestrator;

public static class LadderChoicePreprocessor
{
    public static IReadOnlyList<ChoiceCandidate> Prepare(
        IEnumerable<ChoiceCandidate> candidates, ResourceBudget budget)
    {
        ArgumentNullException.ThrowIfNull(candidates);
        ArgumentNullException.ThrowIfNull(budget);
        budget.Validate();
        var items = candidates.ToArray();
        if (items.Any(x => x is null || string.IsNullOrWhiteSpace(x.Id) ||
            x.CpuUnits == 0 || x.MemoryBytes <= 0 || !Enum.IsDefined(x.Priority) || x.Sequence <= 0))
            throw new ArgumentException("Every candidate needs an ID and positive, valid estimates.", nameof(candidates));

        return items.Where(x => x.CpuUnits <= budget.CpuUnits && x.MemoryBytes <= budget.MemoryBytes)
            .OrderByDescending(x => x.Priority)
            .ThenBy(x => x.DeadlineUtc ?? DateTimeOffset.MaxValue)
            .ThenBy(x => x.MemoryBytes)
            .ThenBy(x => x.CpuUnits)
            .ThenBy(x => x.Sequence)
            .ThenBy(x => x.Id, StringComparer.Ordinal)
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
        if (request.EstimatedCpuUnits == 0 || request.EstimatedMemoryBytes <= 0 ||
            !Enum.IsDefined(request.Priority))
            throw new ArgumentOutOfRangeException(nameof(request), "Task estimates and priority must be valid.");

        return new ConcreteTask(request.Id.Trim(), request.Goal.Trim(), request.Target.Trim(),
            request.AcceptanceCriterion.Trim(), request.Priority, request.EstimatedCpuUnits,
            request.EstimatedMemoryBytes, request.DeadlineUtc, new[] { "prepare", "execute", "verify" });
    }

    private static void RequireText(string value, string field)
    {
        if (string.IsNullOrWhiteSpace(value) || value.Length > 512)
            throw new ArgumentException("Task fields must contain 1..512 non-whitespace characters.", field);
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
                !Enum.IsDefined(intent.Kind) || !Enum.IsDefined(intent.Priority) || intent.Sequence <= 0)
                throw new ArgumentException("Operation intents require valid identity, key, kind and sequence.", nameof(intents));

            var key = intent.IdempotencyKey.Trim();
            if (unique.TryGetValue(key, out var previous))
            {
                if (previous.TaskId != intent.TaskId || previous.Kind != intent.Kind || previous.Target != intent.Target)
                    throw new InvalidOperationException("An idempotency key was reused for a different operation.");
                continue;
            }
            unique.Add(key, intent with { IdempotencyKey = key });
        }

        return unique.Values.OrderByDescending(x => x.Priority)
            .ThenBy(x => x.DeadlineUtc ?? DateTimeOffset.MaxValue)
            .ThenBy(x => x.Sequence)
            .ThenBy(x => x.IdempotencyKey, StringComparer.Ordinal)
            .ToArray();
    }
}

public static class EnhancedWorkBalancer
{
    public static WorkerLoad Choose(IEnumerable<WorkerLoad> workers)
    {
        ArgumentNullException.ThrowIfNull(workers);
        var items = workers.ToArray();
        if (items.Length == 0 || items.Any(x => x is null || string.IsNullOrWhiteSpace(x.WorkerId)))
            throw new ArgumentException("A non-empty worker set with stable IDs is required.", nameof(workers));

        return items.Select(x => new { Worker = x, Score = NativeResourcePolicy.WorkerLoad(x) })
            .OrderBy(x => x.Score)
            .ThenBy(x => x.Worker.ActiveTasks)
            .ThenBy(x => x.Worker.WorkerId, StringComparer.Ordinal)
            .First().Worker;
    }
}
