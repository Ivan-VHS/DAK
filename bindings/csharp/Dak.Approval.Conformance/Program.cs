using System.Text.Json;
using Dak.Approval.Interop;

if (args.Length != 1)
{
    Console.Error.WriteLine("usage: Dak.Approval.Conformance <approval-money-v1.json>");
    return 2;
}

using JsonDocument document = JsonDocument.Parse(File.ReadAllText(args[0]));
JsonElement vectors = document.RootElement.GetProperty("vectors");
int executed = 0;

foreach (JsonElement vector in vectors.EnumerateArray())
{
    string id = vector.GetProperty("id").GetString() ?? throw new InvalidDataException("vector id is missing");
    string operation = vector.GetProperty("operation").GetString() ?? throw new InvalidDataException("operation is missing");

    switch (operation)
    {
        case "rescale":
        {
            var value = new MoneyAmount(
                vector.GetProperty("amount_minor").GetInt64(),
                vector.GetProperty("from_scale").GetInt32(),
                vector.GetProperty("currency").GetString()!);
            long actual = value.RescaleTo(vector.GetProperty("to_scale").GetInt32()).MinorUnits;
            Check(id, actual, vector.GetProperty("expected_minor").GetInt64());
            break;
        }
        case "rescale-error":
        {
            var value = new MoneyAmount(
                vector.GetProperty("amount_minor").GetInt64(),
                vector.GetProperty("from_scale").GetInt32(),
                vector.GetProperty("currency").GetString()!);
            try
            {
                _ = value.RescaleTo(vector.GetProperty("to_scale").GetInt32());
                throw new InvalidOperationException($"{id}: expected native failure but the operation succeeded");
            }
            catch (ApprovalMoneyException error)
            {
                Check(id, (int)error.Status, vector.GetProperty("expected_status").GetInt32());
            }
            break;
        }
        case "add":
        {
            var left = new MoneyAmount(
                vector.GetProperty("left_minor").GetInt64(),
                vector.GetProperty("left_scale").GetInt32(),
                vector.GetProperty("left_currency").GetString()!);
            var right = new MoneyAmount(
                vector.GetProperty("right_minor").GetInt64(),
                vector.GetProperty("right_scale").GetInt32(),
                vector.GetProperty("right_currency").GetString()!);
            MoneyAmount result = left + right;
            Check(id, result.MinorUnits, vector.GetProperty("expected_minor").GetInt64());
            Check(id + "/scale", result.Scale, vector.GetProperty("expected_scale").GetInt32());
            break;
        }
        case "compare":
        {
            var left = new MoneyAmount(
                vector.GetProperty("left_minor").GetInt64(),
                vector.GetProperty("left_scale").GetInt32(),
                vector.GetProperty("left_currency").GetString()!);
            var right = new MoneyAmount(
                vector.GetProperty("right_minor").GetInt64(),
                vector.GetProperty("right_scale").GetInt32(),
                vector.GetProperty("right_currency").GetString()!);
            Check(id, left.CompareTo(right), vector.GetProperty("expected_ordering").GetInt32());
            break;
        }
        case "compare-error":
        {
            var left = new MoneyAmount(
                vector.GetProperty("left_minor").GetInt64(),
                vector.GetProperty("left_scale").GetInt32(),
                vector.GetProperty("left_currency").GetString()!);
            var right = new MoneyAmount(
                vector.GetProperty("right_minor").GetInt64(),
                vector.GetProperty("right_scale").GetInt32(),
                vector.GetProperty("right_currency").GetString()!);
            try
            {
                _ = left.CompareTo(right);
                throw new InvalidOperationException($"{id}: expected native failure but the operation succeeded");
            }
            catch (ApprovalMoneyException error)
            {
                Check(id, (int)error.Status, vector.GetProperty("expected_status").GetInt32());
            }
            break;
        }
        case "ratio":
        {
            var amount = new MoneyAmount(
                vector.GetProperty("amount_minor").GetInt64(),
                2,
                "USD");
            long actual = amount.ApplyRatio(
                vector.GetProperty("numerator").GetInt64(),
                vector.GetProperty("denominator").GetInt64()).MinorUnits;
            Check(id, actual, vector.GetProperty("expected_minor").GetInt64());
            break;
        }
        default:
            throw new InvalidDataException($"unsupported vector operation: {operation}");
    }

    executed++;
}

if (executed != vectors.GetArrayLength())
{
    throw new InvalidOperationException("not all conformance vectors were executed");
}

Console.WriteLine($"DAK approval C#/.NET 8 conformance passed: {executed} vectors");
return 0;

static void Check<T>(string id, T actual, T expected) where T : IEquatable<T>
{
    if (!actual.Equals(expected))
    {
        throw new InvalidOperationException($"{id}: expected {expected}, got {actual}");
    }
}
