begin;

create extension if not exists pgtap with schema extensions;
select plan(33);

select extensions.has_table('public', 'ecosystem_rate_limit_buckets', 'rate-limit bucket table exists');
select extensions.has_table('public', 'ecosystem_idempotency_keys', 'idempotency table exists');
select extensions.has_table('public', 'ecosystem_feature_flags', 'feature-flag table exists');
select extensions.has_table('public', 'ecosystem_tenant_quotas', 'tenant quota table exists');
select extensions.has_table('public', 'ecosystem_usage_counters', 'usage counter table exists');
select extensions.has_table('public', 'ecosystem_job_queue', 'persistent job queue exists');
select extensions.has_table('public', 'ecosystem_webhook_subscriptions', 'webhook subscription table exists');
select extensions.has_table('public', 'ecosystem_webhook_deliveries', 'webhook outbox exists');

select extensions.ok((select relrowsecurity from pg_class where oid = 'public.ecosystem_rate_limit_buckets'::regclass), 'rate limits are RLS protected');
select extensions.ok((select relrowsecurity from pg_class where oid = 'public.ecosystem_idempotency_keys'::regclass), 'idempotency data is RLS protected');
select extensions.ok((select relrowsecurity from pg_class where oid = 'public.ecosystem_job_queue'::regclass), 'job queue is RLS protected');
select extensions.ok(not has_table_privilege('authenticated', 'public.ecosystem_rate_limit_buckets', 'SELECT'), 'clients cannot read internal rate-limit buckets');
select extensions.ok(not has_table_privilege('authenticated', 'public.ecosystem_idempotency_keys', 'INSERT'), 'clients cannot forge idempotency state');

insert into auth.users (id, aud, role, email, encrypted_password, email_confirmed_at, created_at, updated_at)
values ('30000000-0000-4000-8000-000000000003', 'authenticated', 'authenticated', 'saas-common@example.invalid', '', now(), now(), now());

insert into public.ecosystem_organizations (id, slug, display_name, created_by)
values ('30000000-0000-4000-8000-000000000030', 'saas-common', 'SaaS Common', '30000000-0000-4000-8000-000000000003');

insert into public.ecosystem_projects (id, organization_id, project_key, display_name, created_by)
values ('30000000-0000-4000-8000-000000000031', '30000000-0000-4000-8000-000000000030', 'reaper', 'Reaper Cloud', '30000000-0000-4000-8000-000000000003');

insert into public.ecosystem_feature_flags (
  organization_id, project_key, flag_key, enabled, allowed_user_ids
) values (
  '30000000-0000-4000-8000-000000000030', 'reaper', 'common-v1', true,
  array['30000000-0000-4000-8000-000000000003'::uuid]
);

insert into public.ecosystem_tenant_quotas (
  organization_id, project_key, metric, hard_limit, period_start, period_end
) values
  ('30000000-0000-4000-8000-000000000030', 'reaper', 'api.calls', 3,
   now() - interval '1 hour', now() + interval '1 hour'),
  ('30000000-0000-4000-8000-000000000030', 'reaper', 'api.overflow', 5,
   now() - interval '1 hour', now() + interval '1 hour'),
  ('30000000-0000-4000-8000-000000000030', 'reaper', 'api.max', 9223372036854775807,
   now() - interval '1 hour', now() + interval '1 hour');

insert into public.ecosystem_webhook_subscriptions (
  id, organization_id, project_key, event_name, endpoint_url, secret_reference
) values (
  '30000000-0000-4000-8000-000000000032',
  '30000000-0000-4000-8000-000000000030',
  'reaper', 'artifact.created', 'https://hooks.example.invalid/reaper',
  'vault://ecosystem/reaper/webhook'
);

select set_config('request.jwt.claim.sub', '30000000-0000-4000-8000-000000000003', true);
select set_config('request.jwt.claims', '{"sub":"30000000-0000-4000-8000-000000000003","role":"authenticated"}', true);
set local role authenticated;

select extensions.is(
  (select allowed from public.consume_ecosystem_rate_limit('30000000-0000-4000-8000-000000000030', 'api.request', 2, 60)),
  true, 'first rate-limited request is allowed'
);
select extensions.is(
  (select allowed from public.consume_ecosystem_rate_limit('30000000-0000-4000-8000-000000000030', 'api.request', 2, 60)),
  true, 'request at configured capacity is allowed'
);
select extensions.is(
  (select allowed from public.consume_ecosystem_rate_limit('30000000-0000-4000-8000-000000000030', 'api.request', 2, 60)),
  false, 'request above configured rate limit is denied'
);

select extensions.is(
  (select disposition from public.reserve_ecosystem_idempotency('30000000-0000-4000-8000-000000000030', 'request-0001', repeat('a', 64))),
  'reserved', 'first idempotency attempt reserves the key'
);
select extensions.is(
  (select disposition from public.reserve_ecosystem_idempotency('30000000-0000-4000-8000-000000000030', 'request-0001', repeat('a', 64))),
  'in_progress', 'duplicate in-flight request is not executed twice'
);
select extensions.is(
  (select disposition from public.reserve_ecosystem_idempotency('30000000-0000-4000-8000-000000000030', 'request-0001', repeat('b', 64))),
  'conflict', 'same key with different payload digest is rejected'
);
select extensions.is(
  public.complete_ecosystem_idempotency('30000000-0000-4000-8000-000000000030', 'request-0001', '{"ok":true}'::jsonb),
  true, 'actor can complete their pending idempotency reservation'
);
select extensions.is(
  (select disposition from public.reserve_ecosystem_idempotency('30000000-0000-4000-8000-000000000030', 'request-0001', repeat('a', 64))),
  'replay', 'completed idempotent request is identified for response replay'
);
select extensions.is(
  (select response->>'ok' from public.reserve_ecosystem_idempotency('30000000-0000-4000-8000-000000000030', 'request-0001', repeat('a', 64))),
  'true', 'stored response is returned on replay'
);

select extensions.is(
  (public.consume_ecosystem_quota('30000000-0000-4000-8000-000000000030', 'reaper', 'api.calls', 2)->>'allowed')::boolean,
  true, 'quota permits usage within hard limit'
);
select extensions.is(
  (public.consume_ecosystem_quota('30000000-0000-4000-8000-000000000030', 'reaper', 'api.calls', 2)->>'allowed')::boolean,
  false, 'quota denies usage above hard limit'
);

reset role;
insert into public.ecosystem_usage_counters (
  organization_id, project_key, metric, period_start, used_units
)
select q.organization_id, q.project_key, q.metric, q.period_start,
       case q.metric
         when 'api.overflow' then 9223372036854775805::bigint
         when 'api.max' then 9223372036854775804::bigint
       end
from public.ecosystem_tenant_quotas q
where q.organization_id = '30000000-0000-4000-8000-000000000030'
  and q.project_key = 'reaper'
  and q.metric in ('api.overflow', 'api.max');
set local role authenticated;

select extensions.is(
  (public.consume_ecosystem_quota('30000000-0000-4000-8000-000000000030', 'reaper', 'api.overflow', 3)->>'allowed')::boolean,
  false, 'quota rejects additions that exceed the signed BIGINT counter range'
);
select extensions.is(
  (public.consume_ecosystem_quota('30000000-0000-4000-8000-000000000030', 'reaper', 'api.overflow', 3)->>'overage')::numeric,
  9223372036854775803::numeric, 'quota reports exact numeric overage without BIGINT overflow'
);
select extensions.is(
  (public.consume_ecosystem_quota('30000000-0000-4000-8000-000000000030', 'reaper', 'api.max', 3)->>'allowed')::boolean,
  true, 'quota accepts an exact BIGINT_MAX boundary total'
);
select extensions.is(
  (public.consume_ecosystem_quota('30000000-0000-4000-8000-000000000030', 'reaper', 'api.max', 1)->>'remaining')::bigint,
  0::bigint, 'quota leaves zero remaining at the maximum representable total'
);
select extensions.is(
  public.ecosystem_feature_enabled('30000000-0000-4000-8000-000000000030', 'reaper', 'common-v1'),
  true, 'feature flag is enabled only for allowlisted member'
);

select extensions.ok(
  public.enqueue_ecosystem_job('30000000-0000-4000-8000-000000000030', 'reaper', 'audit.export', '{"format":"json"}'::jsonb, 10, 3) is not null,
  'authorized contributor can enqueue a bounded job'
);

reset role;
set local role service_role;

select extensions.is(
  (select count(*)::integer from public.claim_ecosystem_jobs(10)),
  1, 'trusted service role atomically claims available jobs'
);
select extensions.is(
  public.enqueue_ecosystem_webhook_event(
    '30000000-0000-4000-8000-000000000030',
    'reaper',
    '30000000-0000-4000-8000-000000000033',
    'artifact.created',
    '{"artifact_id":"a-1"}'::jsonb
  ),
  1, 'matching webhook envelope enters durable outbox'
);
select extensions.is(
  (select count(*)::integer from public.ecosystem_webhook_deliveries),
  1, 'webhook outbox delivery is deduplicated and persisted'
);

select * from extensions.finish();
rollback;
