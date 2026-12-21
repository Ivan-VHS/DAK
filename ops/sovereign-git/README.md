# Ivan-VHS Sovereign Git Host

This directory defines the first self-hosted Git control plane for the Ivan-VHS
portfolio. It is provisioned from DAK so the eight repositories can converge on
one internal source of truth without inventing a ninth Git project before a host
exists.

## Included services

- Forgejo 17 rootless image for Git over SSH/HTTPS, pull requests, packages and
  Actions metadata.
- PostgreSQL for durable service state.
- Caddy for TLS termination using its internal CA.
- Separate edge and database networks. PostgreSQL has no published host port.
- Loopback-only published ports by default. LAN/VPN exposure must be an
  explicit operator decision.

Actions are enabled and use the internal DEFAULT_ACTIONS_URL. Mirror the pinned
actions/checkout repository into the internal Forgejo namespace
actions/checkout before enabling the repository workflows under
.forgejo/workflows/.

### Mirror the pinned checkout action

Create an `actions` organization (or owner namespace) and an empty
`actions/checkout` repository in Forgejo. Add the worker/operator SSH public
key to an account allowed to push to that repository, and verify the host key
before using it.

The mirror script fetches the upstream checkout repository during provisioning,
checks that the commit pinned by the repository workflows exists, and pushes
branches and tags to the internal host. It never prunes destination refs. Run a
dry-run first:

```sh
export IVHS_CHECKOUT_MIRROR_URL="ssh://git@git.internal.example:2222/actions/checkout.git" # replace host and port with values from .env
bash scripts/mirror-checkout-action.sh
```

Then apply the non-destructive branch/tag update explicitly:

```sh
bash scripts/mirror-checkout-action.sh --apply --confirm-action actions/checkout
```

The script re-clones the destination and verifies the pinned
`11bd71901bbe5b1630ceea73d27597364c9af683` commit after the write. The
provisioning host needs upstream Git access for the initial mirror; Forgejo
Actions jobs resolve the action from the internal Forgejo host.

## Prepare images and secrets

1. Copy .env.example to .env.
2. Resolve and review the current supported image tags, pull the selected images,
   inspect their repository digests, and replace every placeholder with a full
   name:tag@sha256:<64-hex-digest> reference.
3. Generate two independent secrets, for example:

   ~~~sh
   openssl rand -hex 32
   openssl rand -hex 32
   ~~~

   Use one for POSTGRES_PASSWORD and a different one for
   FORGEJO_ADMIN_PASSWORD.
4. Set the internal DNS name and HTTPS root URL. The hostname in
   FORGEJO_ROOT_URL and FORGEJO_ACTIONS_URL must match FORGEJO_DOMAIN.
5. Protect the file and validate it:

   ~~~sh
   chmod 600 .env
   python3 scripts/check-config.py
   ~~~

The config checker refuses unpinned images, placeholder secrets, weak
passwords, non-HTTPS public URLs, mismatched hostnames and permissive .env
permissions. Do not commit .env, state directories, CA keys, runner tokens or
backups.

## Deploy and bootstrap

Run from this directory:

~~~sh
bash scripts/deploy.sh
bash scripts/bootstrap-admin.sh
python3 scripts/healthcheck.py --ca /path/to/caddy-root-ca.crt
~~~

Caddy creates an internal CA. Its public root certificate is stored at
`state/caddy/data/caddy/pki/authorities/local/root.crt`. Export and distribute
only that public certificate to trusted client devices through a separate
authenticated channel; never copy the CA private key. The Caddy data directory
contains the CA private key and must be protected as a credential store. The initial binds listen on loopback. For LAN/VPN
use, update the bind addresses and firewall rules deliberately, then verify DNS,
TLS trust and SSH reachability from a client.

The Forgejo UI and SSH service use the hostname in the manifest. PostgreSQL is
reachable only on the private backend network. The deploy script prepares the Forgejo bind mount with UID/GID 1000 required by the rootless container; run it with sufficient permission to apply that ownership.

## Actions and runners

Forgejo Actions workflows live in each repository under .forgejo/workflows/.
Forgejo does not execute jobs itself; a Forgejo Runner must be installed and
registered separately. The runner configuration example is in
runner/config.example.yaml.

Do not install the runner on this Git host. Use a separate worker VM or machine,
register it at repository scope (or the narrowest organization scope), use an
ephemeral registration and run exactly one job per disposable worker. The
default runner config uses Docker job containers, no privileged mode, no
host network and no writable host volumes. Keep release-signing credentials
off general PR runners.

The workflow action source must be internal. Mirror actions/checkout to
actions/checkout on this Forgejo host and keep the repository at the exact
pinned commit used in .forgejo/workflows/sovereign-readiness.yml. Configure
the action prefix in Forgejo as https://git.internal.example/ (replace with
the actual host). Runner job images must also be available from an internal
OCI registry and pinned by digest. Warm caches before enabling offline-only
builds.

## Backups and restore

~~~sh
bash scripts/backup.sh ./backups/forgejo-$(date -u +%Y%m%dT%H%M%SZ)
bash scripts/restore.sh ./backups/EXISTING_BACKUP --confirm-overwrite
~~~

Backup pauses Forgejo and Caddy while it takes a PostgreSQL dump and archives
both the Forgejo data directory and the persistent Caddy data/configuration.
This preserves the internal CA identity across restore. Restore validates the
archive paths and SHA-256 checksums, creates a pre-restore safety backup,
restores the database and both state trees, and attempts rollback to the safety
snapshot if the restore fails. Use backup format v2, store backups on a separate
encrypted medium, and perform restore drills against a disposable instance.
The Git bundle tool in each repository backs up Git refs and objects; this host
backup additionally captures service state, TLS authority and database data.

## Network and runner boundaries

The edge and backend subnets are fixed in compose.yaml; change them if they
overlap with an existing network. The Caddy certificate uses an internal CA,
not a public certificate authority. The initial host binds are loopback-only.
Do not expose PostgreSQL, the Forgejo internal HTTP listener or a Docker socket
to the public network.

Forgejo Actions runs repository-controlled code. A branch rule alone is not a
sandbox: protect workflow files, limit who can write repositories, do not expose
secrets to untrusted PR jobs, scope runner registration narrowly, and destroy
ephemeral workers after each job. Never use a host runner label for untrusted
code.

## Current deployment state

This is deployable infrastructure code, not proof of a running service. No
server, DNS record, TLS trust installation, internal registry, runner, secret
or hardware resource is provisioned by committing these files. Deployment is
complete only after the operator supplies the pinned image digests, secrets,
host, worker machines and verifies the health and restore procedures.
