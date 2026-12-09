# Ephemeral Forgejo Runner

Run workers on a machine or VM separate from the Forgejo host. A workflow is
repository-controlled code; the Runner is an intentional remote-code-execution
boundary.

## Required posture

- Register at repository scope. Use organization scope only when the same trust
  policy applies to every repository in that organization.
- Register with the ephemeral option and execute one job with
  forgejo-runner one-job. Destroy or re-image the worker after the job.
- Use the Docker label in config.example.yaml. Never use a host label for PR
  workflows.
- Keep privileged=false, network empty (Runner creates a per-job isolated
  network), valid_volumes empty, and do not pass the host Docker socket into
  jobs.
- Pin the job container by digest and mirror it into the internal OCI registry.
- Restrict worker egress to the Forgejo endpoint, action mirror, package/cache
  mirrors and explicitly required services. Do not route worker traffic into
  the Git host database network.
- Do not expose release signing keys, deploy credentials or administrator
  tokens to untrusted PR jobs.

## Register an ephemeral runner

On the Forgejo host, generate a fresh 40-character runner secret and register
one worker for the repository scope:

~~~sh
export FORGEJO_RUNNER_NAME=pytyliki-one-job-01
export FORGEJO_RUNNER_SCOPE=Ivan-VHS/Pytyliki
export FORGEJO_RUNNER_SECRET="$(openssl rand -hex 20)"
bash runner/register-ephemeral.sh
~~~

Use a unique name and secret per worker. The registration command returns the
runner identity information needed in the worker's private configuration.
Populate a copy of config.example.yaml on the worker, set the actual Forgejo
URL, UUID, token and the internally mirrored job image digest, then chmod 600
the config file. Use the same 40-character secret as the runner config token, and protect the UUID/token pair as credentials.

Run the worker for one job:

~~~sh
export FORGEJO_RUNNER_CONFIG="$HOME/.config/forgejo-runner/config.yml"
bash runner/run-one-job.sh
~~~

The one-job command exits after a job is completed or its registration expires.
Do not replace it with a persistent daemon for untrusted repository workflows.
