-- SaaS Common v1 persistent adapter for the DAK Ecosystem Cloud.
-- The Reaper module remains the canonical pure-policy implementation.
-- This migration supplies the atomic storage/transaction primitives that RPR itself does not.
-- No payment gateway calls, HTTP delivery, secret material or service-role credentials are exposed.

create table if not exists public.ecosystem_rate_limit_buckets (
  organization_id uuid not null references public.ecosystem_organizations(id) on delete cascade,
  actor_id uuid not null references auth.users(id) on delete cascade,
  scope text not null check (scope ~ '^[a-z][a-z0-9_.:-]{0,79}$'),
  window_started_at timestamptz not null,
  request_count integer not null default 0 check (request_count >= 0),
  updated_at timestamptz not null default now(),
  primary key (organization_id, actor_id, scope)
);

create table if not exists public.ecosystem_idempotency_keys (
  organization_id uuid not null references public.ecosystem_organizations(id) on delete cascade,
  actor_id uuid not null references auth.users(id) on delete cascade,
  idempotency_key text not null check (length(idempotency_key) between 8 and 128),
  payload_sha256 text not null check (payload_sha256 ~ '^[a-f0-9]{64}$'),
  state text not null default 'pending' check (state in ('pending', 'completed', 'failed')),
  response jsonb check (response is null or octet_length(response::text) <= 65536),
  created_at timestamptz not null default now(),
  expires_at timestamptz not null,
  primary key (organization_id, actor_id, idempotency_key)
);

create table if not exists public.ecosystem_feature_flags (
  organization_id uuid not null references public.ecosystem_organizations(id) on delete cascade,
  project_key text not null,
  flag_key text not null check (flag_key ~ '^[a-z][a-z0-9_.-]{0,79}$'),
  enabled boolean not null default false,
  allowed_user_ids uuid[] not null default '{}'::uuid[],
  blocked_user_ids uuid[] not null default '{}'::uuid[],
  configuration jsonb not null default '{}'::jsonb check (
    jsonb_typeof(configuration) = 'object' and octet_length(configuration::text) <= 8192
  ),
  updated_at timestamptz not null default now(),
  primary key (organization_id, project_key, flag_key),
  foreign key (organization_id, project_key)
    references public.ecosystem_projects (organization_id, project_key) on delete cascade,
  check (not (allowed_user_ids && blocked_user_ids))
);

create table if not exists public.ecosystem_tenant_quotas (
  organization_id uuid not null references public.ecosystem_organizations(id) on delete cascade,
  project_key text not null,
  metric text not null check (metric ~ '^[a-z][a-z0-9_.-]{0,63}$'),
  hard_limit bigint not null check (hard_limit >= 0),
  period_start timestamptz not null,
  period_end timestamptz not null,
  updated_at timestamptz not null default now(),
  primary key (organization_id, project_key, metric),
  foreign key (organization_id, project_key)
    references public.ecosystem_projects (organization_id, project_key) on delete cascade,
  check (period_end > period_start)
);

create table if not exists public.ecosystem_usage_counters (
  organization_id uuid not null,
  project_key text not null,
  metric text not null,
  period_start timestamptz not null,
  used_units bigint not null default 0 check (used_units >= 0),
  updated_at timestamptz not null default now(),
  primary key (organization_id, project_key, metric, period_start),
  foreign key (organization_id, project_key, metric)
    references public.ecosystem_tenant_quotas (organization_id, project_key, metric) on delete cascade
);

create table if not exists public.ecosystem_job_queue (
  id uuid primary key default gen_random_uuid(),
  organization_id uuid not null references public.ecosystem_organizations(id) on delete cascade,
  project_key text not null,
  job_kind text not null check (job_kind ~ '^[a-z][a-z0-9_.-]{0,63}$'),
  payload jsonb not null default '{}'::jsonb check (
    jsonb_typeof(payload) = 'object' and octet_length(payload::text) <= 65536
  ),
  priority integer not null default 0,
  state text not null default 'pending' check (state in ('pending', 'running', 'retrying', 'completed', 'dead_letter')),
  attempts integer not null default 0 check (attempts >= 0),
  max_attempts integer not null default 5 check (max_attempts between 1 and 100),
  available_at timestamptz not null default now(),
  claimed_at timestamptz,
  last_error text check (last_error is null or length(last_error) <= 2048),
  created_at timestamptz not null default now(),
  updated_at timestamptz not null default now(),
  foreign key (organization_id, project_key)
    references public.ecosystem_projects (organization_id, project_key) on delete cascade
);

create index if not exists ecosystem_job_queue_claim_idx
  on public.ecosystem_job_queue (priority desc, available_at, created_at)
  where state in ('pending', 'retrying');

create table if not exists public.ecosystem_webhook_subscriptions (
  id uuid primary key default gen_random_uuid(),
  organization_id uuid not null references public.ecosystem_organizations(id) on delete cascade,
  project_key text not null,
  event_name text not null check (event_name ~ '^[a-z][a-z0-9_.-]{0,95}$'),
  endpoint_url text not null check (endpoint_url ~ '^https://'),
  secret_reference text not null check (length(secret_reference) between 1 and 256),
  active boolean not null default true,
  created_at timestamptz not null default now(),
  updated_at timestamptz not null default now(),
  foreign key (organization_id, project_key)
    references public.ecosystem_projects (organization_id, project_key) on delete cascade,
  unique (organization_id, project_key, event_name, endpoint_url)
);

create table if not exists public.ecosystem_webhook_deliveries (
  id uuid primary key default gen_random_uuid(),
  subscription_id uuid not null references public.ecosystem_webhook_subscriptions(id) on delete cascade,
  organization_id uuid not null references public.ecosystem_organizations(id) on delete cascade,
  event_id uuid not null,
  envelope jsonb not null check (
    jsonb_typeof(envelope) = 'object' and octet_length(envelope::text) <= 65536
  ),
  state text not null default 'pending' check (state in ('pending', 'delivering', 'delivered', 'retrying', 'dead_letter')),
  attempts integer not null default 0 check (attempts >= 0),
  next_attempt_at timestamptz not null default now(),
  last_http_status integer check (last_http_status between 100 and 599),
  last_error text check (last_error is null or length(last_error) <= 2048),
  created_at timestamptz not null default now(),
  updated_at timestamptz not null default now(),
  unique (subscription_id, event_id)
);

create index if not exists ecosystem_webhook_deliveries_due_idx
  on public.ecosystem_webhook_deliveries (next_attempt_at, created_at)
  where state in ('pending', 'retrying');

alter table public.ecosystem_rate_limit_buckets enable row level security;
alter table public.ecosystem_idempotency_keys enable row level security;
alter table public.ecosystem_feature_flags enable row level security;
alter table public.ecosystem_tenant_quotas enable row level security;
alter table public.ecosystem_usage_counters enable row level security;
alter table public.ecosystem_job_queue enable row level security;
alter table public.ecosystem_webhook_subscriptions enable row level security;
alter table public.ecosystem_webhook_deliveries enable row level security;

revoke all on public.ecosystem_rate_limit_buckets from public, anon, authenticated;
revoke all on public.ecosystem_idempotency_keys from public, anon, authenticated;
revoke all on public.ecosystem_feature_flags from public, anon, authenticated;
revoke all on public.ecosystem_tenant_quotas from public, anon, authenticated;
revoke all on public.ecosystem_usage_counters from public, anon, authenticated;
revoke all on public.ecosystem_job_queue from public, anon, authenticated;
revoke all on public.ecosystem_webhook_subscriptions from public, anon, authenticated;
revoke all on public.ecosystem_webhook_deliveries from public, anon, authenticated;

grant all on public.ecosystem_rate_limit_buckets to service_role;
grant all on public.ecosystem_idempotency_keys to service_role;
grant all on public.ecosystem_feature_flags to service_role;
grant all on public.ecosystem_tenant_quotas to service_role;
grant all on public.ecosystem_usage_counters to service_role;
grant all on public.ecosystem_job_queue to service_role;
grant all on public.ecosystem_webhook_subscriptions to service_role;
grant all on public.ecosystem_webhook_deliveries to service_role;

create or replace function public.consume_ecosystem_rate_limit(
  p_organization_id uuid,
  p_scope text,
  p_limit integer,
  p_window_seconds integer,
  p_now timestamptz default clock_timestamp()
)
returns table (allowed boolean, remaining integer, reset_at timestamptz)
language plpgsql
security definer
set search_path = ''
as $$
declare
  v_actor uuid := auth.uid();
  v_now timestamptz := coalesce(p_now, clock_timestamp());
  v_started_at timestamptz;
  v_count integer;
begin
  if v_actor is null or not exists (
    select 1 from public.ecosystem_memberships m
    where m.organization_id = p_organization_id and m.user_id = v_actor
  ) then
    raise exception 'organization membership required' using errcode = '42501';
  end if;
  if p_scope is null or p_scope !~ '^[a-z][a-z0-9_.:-]{0,79}$'
     or p_limit < 1 or p_limit > 100000
     or p_window_seconds < 1 or p_window_seconds > 86400 then
    raise exception 'invalid rate-limit policy' using errcode = '22023';
  end if;

  insert into public.ecosystem_rate_limit_buckets (
    organization_id, actor_id, scope, window_started_at, request_count
  ) values (p_organization_id, v_actor, p_scope, v_now, 0)
  on conflict (organization_id, actor_id, scope) do nothing;

  select b.window_started_at, b.request_count
    into v_started_at, v_count
  from public.ecosystem_rate_limit_buckets b
  where b.organization_id = p_organization_id
    and b.actor_id = v_actor
    and b.scope = p_scope
  for update;

  if v_started_at + make_interval(secs => p_window_seconds) <= v_now then
    v_started_at := v_now;
    v_count := 0;
  end if;

  if v_count >= p_limit then
    update public.ecosystem_rate_limit_buckets
      set window_started_at = v_started_at, request_count = v_count, updated_at = v_now
    where organization_id = p_organization_id and actor_id = v_actor and scope = p_scope;
    return query select false, 0, v_started_at + make_interval(secs => p_window_seconds);
    return;
  end if;

  update public.ecosystem_rate_limit_buckets
    set window_started_at = v_started_at, request_count = v_count + 1, updated_at = v_now
  where organization_id = p_organization_id and actor_id = v_actor and scope = p_scope;

  return query select true, p_limit - v_count - 1, v_started_at + make_interval(secs => p_window_seconds);
end;
$$;

create or replace function public.reserve_ecosystem_idempotency(
  p_organization_id uuid,
  p_idempotency_key text,
  p_payload_sha256 text
)
returns table (disposition text, response jsonb)
language plpgsql
security definer
set search_path = ''
as $$
declare
  v_actor uuid := auth.uid();
  v_inserted integer;
  v_existing public.ecosystem_idempotency_keys%rowtype;
begin
  if v_actor is null or not exists (
    select 1 from public.ecosystem_memberships m
    where m.organization_id = p_organization_id and m.user_id = v_actor
  ) then
    raise exception 'organization membership required' using errcode = '42501';
  end if;
  if p_idempotency_key is null or length(p_idempotency_key) not between 8 and 128
     or p_payload_sha256 is null or p_payload_sha256 !~ '^[a-f0-9]{64}$' then
    raise exception 'invalid idempotency key or payload digest' using errcode = '22023';
  end if;

  insert into public.ecosystem_idempotency_keys (
    organization_id, actor_id, idempotency_key, payload_sha256, state, expires_at
  ) values (
    p_organization_id, v_actor, p_idempotency_key, p_payload_sha256, 'pending', now() + interval '24 hours'
  )
  on conflict (organization_id, actor_id, idempotency_key) do nothing;
  get diagnostics v_inserted = row_count;

  if v_inserted = 1 then
    return query select 'reserved'::text, null::jsonb;
    return;
  end if;

  select k.* into v_existing
  from public.ecosystem_idempotency_keys k
  where k.organization_id = p_organization_id
    and k.actor_id = v_actor
    and k.idempotency_key = p_idempotency_key
  for update;

  if v_existing.expires_at <= now() then
    update public.ecosystem_idempotency_keys
      set payload_sha256 = p_payload_sha256,
          state = 'pending',
          response = null,
          created_at = now(),
          expires_at = now() + interval '24 hours'
    where organization_id = p_organization_id and actor_id = v_actor and idempotency_key = p_idempotency_key;
    return query select 'reserved'::text, null::jsonb;
    return;
  end if;

  if v_existing.payload_sha256 <> p_payload_sha256 then
    return query select 'conflict'::text, null::jsonb;
  elsif v_existing.state = 'completed' then
    return query select 'replay'::text, v_existing.response;
  else
    return query select 'in_progress'::text, null::jsonb;
  end if;
end;
$$;

create or replace function public.complete_ecosystem_idempotency(
  p_organization_id uuid,
  p_idempotency_key text,
  p_response jsonb
)
returns boolean
language plpgsql
security definer
set search_path = ''
as $$
declare
  v_actor uuid := auth.uid();
  v_updated integer;
begin
  if v_actor is null or not exists (
    select 1 from public.ecosystem_memberships m
    where m.organization_id = p_organization_id and m.user_id = v_actor
  ) then
    raise exception 'organization membership required' using errcode = '42501';
  end if;
  if p_response is null or octet_length(p_response::text) > 65536 then
    raise exception 'invalid idempotency response' using errcode = '22023';
  end if;

  update public.ecosystem_idempotency_keys
    set state = 'completed', response = p_response
  where organization_id = p_organization_id
    and actor_id = v_actor
    and idempotency_key = p_idempotency_key
    and state = 'pending'
    and expires_at > now();
  get diagnostics v_updated = row_count;
  return v_updated = 1;
end;
$$;

create or replace function public.consume_ecosystem_quota(
  p_organization_id uuid,
  p_project_key text,
  p_metric text,
  p_units bigint default 1,
  p_now timestamptz default clock_timestamp()
)
returns jsonb
language plpgsql
security definer
set search_path = ''
as $$
declare
  v_actor uuid := auth.uid();
  v_now timestamptz := coalesce(p_now, clock_timestamp());
  v_limit bigint;
  v_period_start timestamptz;
  v_period_end timestamptz;
  v_used bigint;
begin
  if v_actor is null or not exists (
    select 1 from public.ecosystem_memberships m
    where m.organization_id = p_organization_id and m.user_id = v_actor
  ) then
    raise exception 'organization membership required' using errcode = '42501';
  end if;
  if p_units < 1 or p_units > 1000000 then
    raise exception 'invalid quota units' using errcode = '22023';
  end if;

  select q.hard_limit, q.period_start, q.period_end
    into v_limit, v_period_start, v_period_end
  from public.ecosystem_tenant_quotas q
  where q.organization_id = p_organization_id
    and q.project_key = p_project_key
    and q.metric = p_metric
  for update;

  if not found or v_now < v_period_start or v_now >= v_period_end then
    return jsonb_build_object('allowed', false, 'reason', 'quota_not_configured_or_expired');
  end if;

  insert into public.ecosystem_usage_counters (
    organization_id, project_key, metric, period_start, used_units
  ) values (p_organization_id, p_project_key, p_metric, v_period_start, 0)
  on conflict (organization_id, project_key, metric, period_start) do nothing;

  select c.used_units into v_used
  from public.ecosystem_usage_counters c
  where c.organization_id = p_organization_id
    and c.project_key = p_project_key
    and c.metric = p_metric
    and c.period_start = v_period_start
  for update;

  -- Compare in NUMERIC so a near-BIGINT_MAX counter cannot overflow before
  -- the quota denial path has a chance to return a bounded result.
  if v_used::numeric + p_units::numeric > v_limit::numeric then
    return jsonb_build_object(
      'allowed', false, 'used', v_used, 'limit', v_limit,
      'remaining', greatest(v_limit - v_used, 0),
      'overage', (v_used::numeric + p_units::numeric) - v_limit::numeric
    );
  end if;

  update public.ecosystem_usage_counters
    set used_units = v_used + p_units, updated_at = v_now
  where organization_id = p_organization_id
    and project_key = p_project_key
    and metric = p_metric
    and period_start = v_period_start;

  return jsonb_build_object(
    'allowed', true, 'used', v_used + p_units, 'limit', v_limit,
    'remaining', v_limit - (v_used + p_units), 'overage', 0
  );
end;
$$;

create or replace function public.ecosystem_feature_enabled(
  p_organization_id uuid,
  p_project_key text,
  p_flag_key text
)
returns boolean
language plpgsql
stable
security definer
set search_path = ''
as $$
declare
  v_actor uuid := auth.uid();
  v_flag public.ecosystem_feature_flags%rowtype;
begin
  if v_actor is null or not exists (
    select 1 from public.ecosystem_memberships m
    where m.organization_id = p_organization_id and m.user_id = v_actor
  ) then
    return false;
  end if;

  select f.* into v_flag
  from public.ecosystem_feature_flags f
  where f.organization_id = p_organization_id
    and f.project_key = p_project_key
    and f.flag_key = p_flag_key;

  if not found or not v_flag.enabled then
    return false;
  end if;
  if v_actor = any(v_flag.blocked_user_ids) then
    return false;
  end if;
  if cardinality(v_flag.allowed_user_ids) > 0
     and not (v_actor = any(v_flag.allowed_user_ids)) then
    return false;
  end if;
  return true;
end;
$$;

create or replace function public.enqueue_ecosystem_job(
  p_organization_id uuid,
  p_project_key text,
  p_job_kind text,
  p_payload jsonb default '{}'::jsonb,
  p_priority integer default 0,
  p_max_attempts integer default 5
)
returns uuid
language plpgsql
security definer
set search_path = ''
as $$
declare
  v_actor uuid := auth.uid();
  v_job_id uuid;
begin
  if v_actor is null or not exists (
    select 1 from public.ecosystem_memberships m
    where m.organization_id = p_organization_id
      and m.user_id = v_actor
      and m.role in ('owner', 'admin', 'editor', 'contributor')
  ) then
    raise exception 'contributor membership required' using errcode = '42501';
  end if;
  if p_job_kind is null or p_job_kind !~ '^[a-z][a-z0-9_.-]{0,63}$'
     or p_max_attempts not between 1 and 100
     or p_payload is null or jsonb_typeof(p_payload) <> 'object'
     or octet_length(p_payload::text) > 65536 then
    raise exception 'invalid job envelope' using errcode = '22023';
  end if;

  insert into public.ecosystem_job_queue (
    organization_id, project_key, job_kind, payload, priority, max_attempts
  ) values (p_organization_id, p_project_key, p_job_kind, p_payload, p_priority, p_max_attempts)
  returning id into v_job_id;
  return v_job_id;
end;
$$;

create or replace function public.claim_ecosystem_jobs(p_limit integer default 10)
returns setof public.ecosystem_job_queue
language plpgsql
security definer
set search_path = ''
as $$
begin
  if p_limit not between 1 and 100 then
    raise exception 'claim limit must be between 1 and 100' using errcode = '22023';
  end if;

  update public.ecosystem_job_queue
    set state = 'dead_letter', updated_at = now()
  where state in ('pending', 'retrying') and attempts >= max_attempts;

  return query
  with candidates as (
    select q.id
    from public.ecosystem_job_queue q
    where q.state in ('pending', 'retrying')
      and q.available_at <= now()
      and q.attempts < q.max_attempts
    order by q.priority desc, q.available_at asc, q.created_at asc
    for update skip locked
    limit p_limit
  )
  update public.ecosystem_job_queue q
    set state = 'running', attempts = q.attempts + 1, claimed_at = now(), updated_at = now()
  from candidates c
  where q.id = c.id
  returning q.*;
end;
$$;

create or replace function public.enqueue_ecosystem_webhook_event(
  p_organization_id uuid,
  p_project_key text,
  p_event_id uuid,
  p_event_name text,
  p_payload jsonb
)
returns integer
language plpgsql
security definer
set search_path = ''
as $$
declare
  v_inserted integer;
begin
  if p_event_id is null or p_event_name is null
     or p_event_name !~ '^[a-z][a-z0-9_.-]{0,95}$'
     or p_payload is null or jsonb_typeof(p_payload) <> 'object'
     or octet_length(p_payload::text) > 65536 then
    raise exception 'invalid webhook envelope' using errcode = '22023';
  end if;

  insert into public.ecosystem_webhook_deliveries (
    subscription_id, organization_id, event_id, envelope
  )
  select s.id, s.organization_id, p_event_id,
    jsonb_build_object(
      'id', p_event_id,
      'event', p_event_name,
      'tenant_id', p_organization_id,
      'created_at', now(),
      'api_version', '2026-12',
      'data', p_payload
    )
  from public.ecosystem_webhook_subscriptions s
  where s.organization_id = p_organization_id
    and s.project_key = p_project_key
    and s.active
    and (s.event_name = p_event_name or s.event_name = '*')
  on conflict (subscription_id, event_id) do nothing;
  get diagnostics v_inserted = row_count;
  return v_inserted;
end;
$$;

revoke all on function public.consume_ecosystem_rate_limit(uuid, text, integer, integer, timestamptz) from public, anon;
revoke all on function public.reserve_ecosystem_idempotency(uuid, text, text) from public, anon;
revoke all on function public.complete_ecosystem_idempotency(uuid, text, jsonb) from public, anon;
revoke all on function public.consume_ecosystem_quota(uuid, text, text, bigint, timestamptz) from public, anon;
revoke all on function public.ecosystem_feature_enabled(uuid, text, text) from public, anon;
revoke all on function public.enqueue_ecosystem_job(uuid, text, text, jsonb, integer, integer) from public, anon;
revoke all on function public.claim_ecosystem_jobs(integer) from public, anon, authenticated;
revoke all on function public.enqueue_ecosystem_webhook_event(uuid, text, uuid, text, jsonb) from public, anon, authenticated;

grant execute on function public.consume_ecosystem_rate_limit(uuid, text, integer, integer, timestamptz) to authenticated;
grant execute on function public.reserve_ecosystem_idempotency(uuid, text, text) to authenticated;
grant execute on function public.complete_ecosystem_idempotency(uuid, text, jsonb) to authenticated;
grant execute on function public.consume_ecosystem_quota(uuid, text, text, bigint, timestamptz) to authenticated;
grant execute on function public.ecosystem_feature_enabled(uuid, text, text) to authenticated;
grant execute on function public.enqueue_ecosystem_job(uuid, text, text, jsonb, integer, integer) to authenticated;
grant execute on function public.claim_ecosystem_jobs(integer) to service_role;
grant execute on function public.enqueue_ecosystem_webhook_event(uuid, text, uuid, text, jsonb) to service_role;

comment on table public.ecosystem_rate_limit_buckets is
  'Atomic fixed-window request counters. Access is through the membership-checking RPC only.';
comment on table public.ecosystem_idempotency_keys is
  'Per-actor idempotency reservations and replay responses; raw secrets are never stored.';
comment on table public.ecosystem_job_queue is
  'Persistent queue metadata. A separate trusted worker must perform and acknowledge jobs.';
comment on table public.ecosystem_webhook_deliveries is
  'Durable webhook delivery outbox. No network delivery is performed by this migration.';
